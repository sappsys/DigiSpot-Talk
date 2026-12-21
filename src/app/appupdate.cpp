/*
    Copyright (C) 2026 M8NLR

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#include "digispottalk.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QCoreApplication>
#include <QRegularExpression>
#include "updateswap.h"
#include <QTimer>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

namespace {

struct AppVersion {
    int major = 0;
    int minor = 0;
    int patch = 0;
    int letter = 0;
    bool ok = false;
};

AppVersion parseAppVersion(QString text)
{
    text = text.trimmed();
    if (text.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
        text = text.mid(1);
    static const QRegularExpression re(QStringLiteral("^(\\d+)\\.(\\d+)\\.(\\d+)([A-Za-z])?$"));
    const QRegularExpressionMatch match = re.match(text);
    AppVersion version;
    if (!match.hasMatch())
        return version;
    version.major = match.captured(1).toInt();
    version.minor = match.captured(2).toInt();
    version.patch = match.captured(3).toInt();
    if (!match.captured(4).isEmpty())
        version.letter = match.captured(4).at(0).toLower().unicode() - QChar(QLatin1Char('a')).unicode() + 1;
    version.ok = true;
    return version;
}

bool isNewerVersion(const AppVersion &candidate, const AppVersion &current)
{
    if (!candidate.ok || !current.ok)
        return false;
    if (candidate.major != current.major)
        return candidate.major > current.major;
    if (candidate.minor != current.minor)
        return candidate.minor > current.minor;
    if (candidate.patch != current.patch)
        return candidate.patch > current.patch;
    return candidate.letter > current.letter;
}

// "sha256:<64 hex>" (GitHub asset digest) or a .sha256 file body ("<hex>  name").
QString parseSha256(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("(?:^|[^0-9A-Fa-f])([0-9A-Fa-f]{64})(?:[^0-9A-Fa-f]|$)"));
    QString t = text.trimmed();
    if (t.startsWith(QLatin1String("sha256:"), Qt::CaseInsensitive))
        t = t.mid(7);
    const QRegularExpressionMatch m = re.match(t);
    return m.hasMatch() ? m.captured(1).toLower() : QString();
}

#ifdef Q_OS_ANDROID
QString androidFilesDir()
{
    const QJniObject context(QNativeInterface::QAndroidApplication::context());
    if (!context.isValid())
        return QString();
    const QJniObject dir = context.callObjectMethod("getFilesDir", "()Ljava/io/File;");
    if (!dir.isValid())
        return QString();
    return dir.callObjectMethod("getAbsolutePath", "()Ljava/lang/String;").toString();
}
#endif

// In-app updates: the APK on Android, the zip of the self-contained folder on Windows.
#if defined(Q_OS_ANDROID) || defined(Q_OS_WIN)
constexpr bool kUpdatesSupported = true;
#else
constexpr bool kUpdatesSupported = false;
#endif

bool isUpdateAsset(const QString &name)
{
#ifdef Q_OS_ANDROID
    return name.endsWith(QLatin1String(".apk"), Qt::CaseInsensitive)
        && name.contains(QLatin1String("arm64"), Qt::CaseInsensitive)
        && !name.contains(QLatin1String("debug"), Qt::CaseInsensitive);
#else
    return name.startsWith(QLatin1String("DigiSpot-Talk-"), Qt::CaseInsensitive)
        && name.endsWith(QLatin1String("-windows-x64.zip"), Qt::CaseInsensitive);
#endif
}

#ifndef Q_OS_ANDROID
// Working folder of an update, inside the app folder so files can be moved without copying.
QString desktopUpdateDir()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/.update");
}
#endif

} // namespace

void DigiSpotTalk::publish_app_update(const QString &phase, const QString &available, bool newer, int percent, const QString &detail)
{
    m_appUpdatePhase = phase;
    m_appUpdateAvailable = available;
    m_appUpdateNewer = newer;
    m_appUpdatePercent = percent;
    m_appUpdateDetail = detail;
    emit appUpdateChanged();
    emit app_update_state(phase, available, newer, percent, detail);
}

bool DigiSpotTalk::launch_app_update_installer(const QString &path)
{
#ifdef Q_OS_ANDROID
    const QJniObject context(QNativeInterface::QAndroidApplication::context());
    if (!context.isValid())
        return false;
    const jboolean allowed = QJniObject::callStaticMethod<jboolean>(
        "io/github/sappsys/digispottalk/PlatformBridge",
        "canInstallPackages",
        "(Landroid/content/Context;)Z",
        context.object<jobject>());
    if (!allowed) {
        QJniObject::callStaticMethod<void>(
            "io/github/sappsys/digispottalk/PlatformBridge",
            "openUnknownSourcesSettings",
            "(Landroid/content/Context;)V",
            context.object<jobject>());
        publish_app_update(QStringLiteral("ready"), m_appUpdateVersion, true, -1,
                              QStringLiteral("Allow this app to install updates, then press Update again."));
        return false;
    }
    const jboolean started = QJniObject::callStaticMethod<jboolean>(
        "io/github/sappsys/digispottalk/PlatformBridge",
        "installApk",
        "(Landroid/content/Context;Ljava/lang/String;)Z",
        context.object<jobject>(),
        QJniObject::fromString(path).object<jstring>());
    if (!started) {
        publish_app_update(QStringLiteral("failed"), m_appUpdateVersion, true, -1,
                              QStringLiteral("The installer could not be opened."));
        return false;
    }
    publish_app_update(QStringLiteral("ready"), m_appUpdateVersion, true, -1, QString());
    return true;
#else
    Q_UNUSED(path);
    return false;
#endif
}

void DigiSpotTalk::settle_app_update_reply(QNetworkReply *reply)
{
    if (!reply || m_appUpdateReply != reply)
        return;
    if (m_appUpdatePhase == QLatin1String("downloading"))
        return;
    m_appUpdateReply = nullptr;

    const bool finished = reply->isFinished();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray body = (finished && reply->error() == QNetworkReply::NoError) ? reply->readAll() : QByteArray();
    if (!finished || reply->error() != QNetworkReply::NoError)
        qDebug() << "Update check ended:" << status << reply->errorString();
    reply->disconnect(this);
    if (!finished)
        reply->abort();
    reply->deleteLater();

    // A finished empty list is a real answer: nothing has been published. A transport
    // error, a timeout, or a body that is not the release list is a failed check.
    if (!finished || reply->error() != QNetworkReply::NoError || status >= 400) {
        m_appUpdateNewer = false;
        m_appUpdateUrl.clear();
        m_appUpdateVersion.clear();
        publish_app_update(QStringLiteral("failed"), QString(), false, -1, QString());
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(body);
    QJsonArray releases;
    if (doc.isArray())
        releases = doc.array();
    else if (doc.isObject())
        releases.append(doc.object());
    else if (!body.isEmpty()) {
        m_appUpdateNewer = false;
        m_appUpdateUrl.clear();
        m_appUpdateVersion.clear();
        publish_app_update(QStringLiteral("failed"), QString(), false, -1, QString());
        return;
    }

    const AppVersion current = parseAppVersion(get_software_build());
    AppVersion published;
    QString version;
    QString url;
    qint64 size = 0;
    QString sha;
    QString shaFileUrl;
    bool sawRelease = false;
    bool sawAsset = false;
    for (const QJsonValue &relVal : releases) {
        const QJsonObject rel = relVal.toObject();
        if (rel.value(QStringLiteral("draft")).toBool() || rel.value(QStringLiteral("prerelease")).toBool())
            continue;
        const AppVersion candidate = parseAppVersion(rel.value(QStringLiteral("tag_name")).toString());
        if (!candidate.ok)
            continue;
        sawRelease = true;
        QString assetUrl;
        QString assetName;
        QString assetSha;
        qint64 assetSize = 0;
        const QJsonArray assets = rel.value(QStringLiteral("assets")).toArray();
        for (const QJsonValue &value : assets) {
            const QJsonObject asset = value.toObject();
            const QString name = asset.value(QStringLiteral("name")).toString();
            const QString download = asset.value(QStringLiteral("browser_download_url")).toString();
            if (!isUpdateAsset(name))
                continue;
            if (!download.startsWith(QLatin1String("https://github.com/sappsys/DigiSpot-Talk/")))
                continue;
            assetUrl = download;
            assetName = name;
            assetSize = asset.value(QStringLiteral("size")).toVariant().toLongLong();
            assetSha = parseSha256(asset.value(QStringLiteral("digest")).toString());
            break;
        }
        if (assetUrl.isEmpty())
            continue;
        // Older releases have no digest field: look for "<asset>.sha256" next to it.
        QString shaUrl;
        if (assetSha.isEmpty()) {
            for (const QJsonValue &value : assets) {
                const QJsonObject asset = value.toObject();
                const QString download = asset.value(QStringLiteral("browser_download_url")).toString();
                if (asset.value(QStringLiteral("name")).toString().compare(assetName + QStringLiteral(".sha256"), Qt::CaseInsensitive) == 0
                    && download.startsWith(QLatin1String("https://github.com/sappsys/DigiSpot-Talk/"))) {
                    shaUrl = download;
                    break;
                }
            }
        }
        sawAsset = true;
        if (published.ok && !isNewerVersion(candidate, published))
            continue;
        published = candidate;
        QString tag = rel.value(QStringLiteral("tag_name")).toString().trimmed();
        if (tag.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
            tag = tag.mid(1);
        version = tag;
        url = assetUrl;
        size = assetSize;
        sha = assetSha;
        shaFileUrl = shaUrl;
    }

    m_appUpdateUrl = url;
    m_appUpdateSize = size;
    m_appUpdateSha256 = sha;
    m_appUpdateShaUrl = shaFileUrl;
    m_appUpdateVersion = version;
    m_appUpdatePath.clear();
    if (sawRelease && !sawAsset) {
        m_appUpdateNewer = false;
        publish_app_update(QStringLiteral("failed"), QString(), false, -1, QString());
        return;
    }
    m_appUpdateNewer = !url.isEmpty() && isNewerVersion(published, current);
    publish_app_update(QStringLiteral("ready"),
                          m_appUpdateNewer ? m_appUpdateVersion : QString(),
                          m_appUpdateNewer,
                          -1,
                          QString());
}

void DigiSpotTalk::check_app_update()
{
    if (!kUpdatesSupported) {
        publish_app_update(QStringLiteral("ready"), QString(), false, -1, QString());
        return;
    }
    if (m_appUpdateReply)
        return;
    if (m_appUpdatePhase == QLatin1String("downloading") || m_appUpdatePhase == QLatin1String("installing"))
        return;
    publish_app_update(QStringLiteral("checking"), QString(), false, -1, QString());
    if (!m_appUpdateNam)
        m_appUpdateNam = new QNetworkAccessManager(this);

    // The list returns an empty array when nothing has been published. /releases/latest
    // answers 404 in that case, and Qt's HTTP/2 client can leave that reply unfinished.
    QNetworkRequest request(QUrl(QStringLiteral("https://api.github.com/repos/sappsys/DigiSpot-Talk/releases?per_page=10")));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("DigiSpotTalk/2026"));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setTransferTimeout(8000);
    request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = m_appUpdateNam->get(request);
    m_appUpdateReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        settle_app_update_reply(reply);
    });
    QTimer::singleShot(8000, this, [this, reply]() {
        if (m_appUpdatePhase != QLatin1String("checking"))
            return;
        if (m_appUpdateReply == reply)
            settle_app_update_reply(reply);
        if (m_appUpdatePhase == QLatin1String("checking")) {
            m_appUpdateNewer = false;
            m_appUpdateUrl.clear();
            publish_app_update(QStringLiteral("failed"), QString(), false, -1, QString());
        }
    });
}

bool DigiSpotTalk::app_update_file_matches(const QString &path) const
{
    if (m_appUpdateSha256.isEmpty())
        return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file))
        return false;
    return QString::fromLatin1(hash.result().toHex()) == m_appUpdateSha256;
}

void DigiSpotTalk::install_app_update()
{
    if (!kUpdatesSupported || !m_appUpdateNewer || m_appUpdateUrl.isEmpty() || m_appUpdateReply)
        return;
    if (m_appUpdatePhase == QLatin1String("installing"))
        return;

    if (m_appUpdateSha256.isEmpty() && !m_appUpdateShaUrl.isEmpty()) {
        // Fetch "<asset>.sha256" first; nothing is ever installed without a checksum.
        if (!m_appUpdateNam)
            m_appUpdateNam = new QNetworkAccessManager(this);
        QNetworkRequest request{QUrl(m_appUpdateShaUrl)};
        request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("DigiSpotTalk/2026"));
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        request.setTransferTimeout(15000);
        publish_app_update(QStringLiteral("downloading"), m_appUpdateVersion, true, 0, QString());
        QNetworkReply *reply = m_appUpdateNam->get(request);
        m_appUpdateReply = reply;
        connect(reply, &QNetworkReply::finished, this, [this, reply]() {
            reply->deleteLater();
            if (m_appUpdateReply == reply)
                m_appUpdateReply = nullptr;
            const QString sha = reply->error() == QNetworkReply::NoError
                                    ? parseSha256(QString::fromLatin1(reply->read(4096)))
                                    : QString();
            if (sha.isEmpty()) {
                // Keep m_appUpdateShaUrl so the next Install tap retries the checksum
                // (a timeout on a flaky connection must not block the update).
                publish_app_update(QStringLiteral("failed"), m_appUpdateVersion, true, -1,
                                   QStringLiteral("Could not get the update's checksum, so it was not installed. Try again."));
                return;
            }
            m_appUpdateSha256 = sha;
            m_appUpdateShaUrl.clear();
            install_app_update();
        });
        return;
    }
    if (m_appUpdateSha256.isEmpty()) {
        publish_app_update(QStringLiteral("failed"), m_appUpdateVersion, true, -1,
                           QStringLiteral("This release has no checksum, so it cannot be verified. Download it from the GitHub releases page instead."));
        return;
    }

#ifndef Q_OS_ANDROID
    const QString work = desktopUpdateDir();
    QDir(work).removeRecursively();   // left over from an earlier attempt
    if (!QDir().mkpath(work)) {
        publish_app_update(QStringLiteral("failed"), m_appUpdateVersion, true, -1,
                           QStringLiteral("The app cannot write to its own folder. Download the new version from the releases page instead."));
        return;
    }
    m_appUpdatePath = work + QStringLiteral("/download.zip");
    start_app_update_download();
#else
    const QString root = androidFilesDir();
    if (root.isEmpty()) {
        publish_app_update(QStringLiteral("failed"), m_appUpdateVersion, true, -1,
                              QStringLiteral("Could not save the update."));
        return;
    }
    const QString dir = root + QStringLiteral("/updates");
    QDir().mkpath(dir);
    QString safe = m_appUpdateVersion;
    safe.remove(QRegularExpression(QStringLiteral("[^0-9A-Za-z.]")));
    m_appUpdatePath = dir + QStringLiteral("/DigiSpot-Talk-") + safe + QStringLiteral("-arm64.apk");

    // A copy from an earlier attempt is only reused when its SHA-256 matches the release.
    const QFileInfo existing(m_appUpdatePath);
    if (existing.isFile() && existing.size() > 0 && app_update_file_matches(m_appUpdatePath)) {
        launch_app_update_installer(m_appUpdatePath);
        return;
    }
    QFile::remove(m_appUpdatePath);
    start_app_update_download();
#endif
}

#ifndef Q_OS_ANDROID
// Unpack the verified zip next to the app, swap the files and restart.
void DigiSpotTalk::install_desktop_update(const QString &zipPath)
{
    publish_app_update(QStringLiteral("installing"), m_appUpdateVersion, true, -1, QString());
    const QString unpackDir = desktopUpdateDir() + QStringLiteral("/new");
    QDir().mkpath(unpackDir);
    const auto failed = [this](const QString &why) {
        qWarning() << "Update install failed:" << why;
        if (!UpdateSwap::hasFiles(desktopUpdateDir() + QStringLiteral("/old"))) {
            QDir(desktopUpdateDir()).removeRecursively();
        } else {
            // The roll-back was incomplete: keep the old files, also at the next start.
            QFile keep(desktopUpdateDir() + QStringLiteral("/keep"));
            if (!keep.open(QIODevice::WriteOnly))
                qWarning() << "Could not mark the old files to be kept";
        }
        publish_app_update(QStringLiteral("failed"), m_appUpdateVersion, true, -1, why);
    };

    QProcess *tar = new QProcess(this);
#ifdef Q_OS_WIN
    // Part of Windows since 10 1803, and unpacks zip files. Full path, so nothing else is run.
    const QString program = qEnvironmentVariable("SystemRoot", QStringLiteral("C:\\Windows")) + QStringLiteral("\\System32\\tar.exe");
#else
    const QString program = QStringLiteral("bsdtar");
#endif
    connect(tar, &QProcess::errorOccurred, this, [tar, failed](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            tar->deleteLater();
            failed(QStringLiteral("The update could not be unpacked."));
        }
    });
    connect(tar, &QProcess::finished, this, [this, tar, unpackDir, failed](int code, QProcess::ExitStatus status) {
        tar->deleteLater();
        const QString exe = QFileInfo(QCoreApplication::applicationFilePath()).fileName();
        const QStringList top = QDir(unpackDir).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        const QString release = unpackDir + QLatin1Char('/') + top.value(0);
        if (status != QProcess::NormalExit || code != 0 || top.size() != 1
            || !QFileInfo(release + QLatin1Char('/') + exe).isFile()) {
            failed(QStringLiteral("The update could not be unpacked."));
            return;
        }
        QString error;
        const QString appDir = QCoreApplication::applicationDirPath();
        const QString oldDir = desktopUpdateDir() + QStringLiteral("/old");
        if (!UpdateSwap::apply(release, appDir, oldDir, &error)) {
            failed(error + QStringLiteral(" The update was not installed."));
            return;
        }
        publish_app_update(QStringLiteral("installing"), m_appUpdateVersion, true, 100, QString());
        if (!QProcess::startDetached(appDir + QLatin1Char('/') + exe, QStringList(), appDir))
            qWarning() << "Update installed, but the new version did not start";
        QCoreApplication::quit();
    });
    // Relative names: tar can stumble over accented characters in a full path.
    tar->setWorkingDirectory(QFileInfo(zipPath).absolutePath());
    tar->start(program, {QStringLiteral("-xf"), QFileInfo(zipPath).fileName(), QStringLiteral("-C"), QStringLiteral("new")});
}

// The files of the previous version stay in use until it has closed, so remove them later.
void DigiSpotTalk::clean_up_desktop_update()
{
    if (!kUpdatesSupported)
        return;
    QTimer::singleShot(15000, this, [this]() {
        if (m_appUpdatePhase != QLatin1String("downloading") && m_appUpdatePhase != QLatin1String("installing")
            && !QFileInfo::exists(desktopUpdateDir() + QStringLiteral("/keep")))
            QDir(desktopUpdateDir()).removeRecursively();
    });
}
#endif

void DigiSpotTalk::start_app_update_download()
{
    m_appUpdateFile = new QFile(m_appUpdatePath);
    if (!m_appUpdateFile->open(QIODevice::WriteOnly)) {
        delete m_appUpdateFile;
        m_appUpdateFile = nullptr;
        publish_app_update(QStringLiteral("failed"), m_appUpdateVersion, true, -1,
                              QStringLiteral("Could not save the update."));
        return;
    }

    if (!m_appUpdateNam)
        m_appUpdateNam = new QNetworkAccessManager(this);
    QNetworkRequest request{QUrl(m_appUpdateUrl)};
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("DigiSpotTalk/2026"));
    request.setRawHeader("Accept", "application/octet-stream");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    // Aborts when no data arrives for 30 s, so a stalled transfer cannot leave the phase
    // stuck at "downloading" (which blocks further checks until restart).
    request.setTransferTimeout(30000);
    m_appUpdatePercent = -1;
    publish_app_update(QStringLiteral("downloading"), m_appUpdateVersion, true, 0, QString());
    m_appUpdateReply = m_appUpdateNam->get(request);

    connect(m_appUpdateReply, &QNetworkReply::readyRead, this, [this]() {
        if (!m_appUpdateReply || !m_appUpdateFile)
            return;
        const QByteArray chunk = m_appUpdateReply->readAll();
        if (m_appUpdateFile->write(chunk) != chunk.size()) {
            qWarning() << "Update download: write failed:" << m_appUpdateFile->errorString();
            m_appUpdateReply->abort();
        }
    });
    connect(m_appUpdateReply, &QNetworkReply::errorOccurred, this, [](QNetworkReply::NetworkError code) {
        qWarning() << "Update download error:" << code;
    });
    connect(m_appUpdateReply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
        const int percent = total > 0 ? int((received * 100) / total) : -1;
        if (percent == m_appUpdatePercent)
            return;
        m_appUpdatePercent = percent;
        publish_app_update(QStringLiteral("downloading"), m_appUpdateVersion, true, percent, QString());
    });
    connect(m_appUpdateReply, &QNetworkReply::finished, this, [this]() {
        QNetworkReply *reply = m_appUpdateReply;
        m_appUpdateReply = nullptr;
        const QString path = m_appUpdatePath;
        bool writeOk = true;
        if (m_appUpdateFile) {
            if (reply) {
                const QByteArray rest = reply->readAll();
                writeOk = m_appUpdateFile->write(rest) == rest.size();
            }
            writeOk = m_appUpdateFile->flush() && writeOk;
            m_appUpdateFile->close();
            delete m_appUpdateFile;
            m_appUpdateFile = nullptr;
        }
        if (reply)
            reply->deleteLater();
        if (!reply || reply->error() != QNetworkReply::NoError || !writeOk) {
            QFile::remove(path);
            publish_app_update(QStringLiteral("failed"), m_appUpdateVersion, true, -1,
                                  reply && reply->error() == QNetworkReply::OperationCanceledError
                                      ? QStringLiteral("The download stalled. Try again.")
                                      : QStringLiteral("The download did not finish."));
            return;
        }
        const qint64 size = QFileInfo(path).size();
        if (size <= 0 || (m_appUpdateSize > 0 && size != m_appUpdateSize)) {
            QFile::remove(path);
            publish_app_update(QStringLiteral("failed"), m_appUpdateVersion, true, -1,
                                  QStringLiteral("The download was incomplete."));
            return;
        }
        if (!app_update_file_matches(path)) {
            QFile::remove(path);
            publish_app_update(QStringLiteral("failed"), m_appUpdateVersion, true, -1,
                                  QStringLiteral("The download did not match the release checksum, so it was not installed."));
            return;
        }
#ifdef Q_OS_ANDROID
        launch_app_update_installer(path);
#else
        install_desktop_update(path);
#endif
    });
}
