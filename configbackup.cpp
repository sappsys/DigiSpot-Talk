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

#include "droidstar.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHash>
#include <QSet>
#include <QPointer>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QVariant>

#ifdef Q_OS_ANDROID
#include <QJniEnvironment>
#include <QJniObject>
#include <QtCore/private/qandroidextras_p.h>
#elif !defined(Q_OS_IOS)
#include <QFileDialog>
#endif

namespace {

const QStringList kSecretKeys = {
    QStringLiteral("BMPASSWORD"),
    QStringLiteral("TGIFPASSWORD"),
    QStringLiteral("ASLPASSWORD"),
};

bool looksLikeSettings(const QStringList &keys)
{
    const QStringList sentinels = {
        QStringLiteral("CALLSIGN"),
        QStringLiteral("DMRID"),
        QStringLiteral("MODE"),
        QStringLiteral("TXTOGGLE"),
        QStringLiteral("AUDIO_NR_MODE"),
        QStringLiteral("BMPASSWORD"),
        QStringLiteral("BMPASSWORD_B64")
    };
    for (const QString &key : sentinels) {
        if (keys.contains(key))
            return true;
    }
    return false;
}

enum class KeyKind { Text, Bool, Number, List };

// Every key this app writes to the settings file. A restore only imports these (plus keys
// this install already has), each checked for its type, so a shared "settings file" cannot
// plant arbitrary keys. Passwords are handled separately (kSecretKeys).
const QHash<QString, KeyKind> &knownKeys()
{
    static const QHash<QString, KeyKind> keys = [] {
        QHash<QString, KeyKind> k;
        for (const char *key : {"MODE", "REFHOST", "DCSHOST", "XRFHOST", "YSFHOST", "FCSHOST", "DMRHOST",
                                "P25HOST", "NXDNHOST", "M17HOST", "IAXHOST", "MODULE", "CALLSIGN", "DMRLAT",
                                "DMRLONG", "DMRLOC", "DMRDESC", "DMRURL", "DMRPKGID", "DMROPTS", "MYCALL",
                                "URCALL", "RPTR1", "RPTR2", "USRTXT", "LOCALHOSTS", "PLAYBACK", "CAPTURE",
                                "TRANSCRIPTION_ENGINE", "TRANSCRIPTION_LANGUAGE", "TRANSCRIPTION_MODEL"})
            k.insert(QString::fromLatin1(key), KeyKind::Text);
        for (const char *key : {"IPV6", "TXTOGGLE", "BM_ODTP", "XRF2REF", "ModemTxInvert", "ModemRxInvert",
                                "ModemPTTInvert", "REPLAY_ENABLED", "REPLAY_ENABLED_CHOICE", "REPLAY_RECORD_TX",
                                "TRANSCRIPTION_ENABLED", "TRANSCRIPTION_LOG_ENABLED", "DMR_SMS_CSBK",
                                "AUDIO_VOICE_ISOLATION", "AUDIO_RX_CLEAN", "AUDIO_HD_UPSCALE", "AUDIO_TX_ENHANCE"})
            k.insert(QString::fromLatin1(key), KeyKind::Bool);
        for (const char *key : {"DMRID", "ESSID", "DMRTGID", "DMRFREQ", "DMRSWID", "TXTIMEOUT", "ModemRxFreq",
                                "ModemTxFreq", "ModemRxOffset", "ModemTxOffset", "ModemRxDCOffset",
                                "ModemTxDCOffset", "ModemRxLevel", "ModemTxLevel", "ModemRFLevel", "ModemTxDelay",
                                "ModemCWIdTxLevel", "ModemDstarTxLevel", "ModemDMRTxLevel", "ModemYSFTxLevel",
                                "ModemP25TxLevel", "ModemNXDNTxLevel", "ModemBaud", "ModemM17CAN",
                                "AUDIO_NR_MODE", "AUDIO_SPK_PREAMP_DB", "AUDIO_RX_JITTER_MS",
                                "REPLAY_STORAGE_MB", "REPLAY_MAX_OVER_SEC", "DMR_SMS_FORMAT"})
            k.insert(QString::fromLatin1(key), KeyKind::Number);
        for (const char *key : {"RECENT_TGIDS", "FAVOURITE_TGIDS"})
            k.insert(QString::fromLatin1(key), KeyKind::List);
        return k;
    }();
    return keys;
}

// Groups written by QML Settings ("qso", "ui2026") and the recent/favourite TG store.
bool isKnownGroupKey(const QString &key)
{
    return key.startsWith(QLatin1String("qso/")) || key.startsWith(QLatin1String("ui2026/"))
        || key.startsWith(QLatin1String("RecentTGIDs/"));
}

bool valueFits(KeyKind kind, const QVariant &value)
{
    if (value.metaType().id() == QMetaType::QStringList)
        return kind == KeyKind::List || kind == KeyKind::Text;   // INI splits unquoted commas
    const QString text = value.toString();
    if (text.size() > 8192 || text.contains(QChar('\0')))
        return false;
    switch (kind) {
    case KeyKind::Bool: {
        const QString t = text.trimmed().toLower();
        return t == QLatin1String("true") || t == QLatin1String("false") || t == QLatin1String("1") || t == QLatin1String("0");
    }
    case KeyKind::Number: {
        bool ok = false;
        text.trimmed().toDouble(&ok);
        return ok || text.trimmed().isEmpty();
    }
    case KeyKind::List:
    case KeyKind::Text:
        return true;
    }
    return false;
}

QString incomingSecret(QSettings &incoming, const QString &rawKey, bool *present)
{
    const QString b64Key = rawKey + QStringLiteral("_B64");
    *present = false;
    if (incoming.contains(b64Key)) {
        const QByteArray b64 = incoming.value(b64Key).toString().trimmed().toLatin1();
        if (!b64.isEmpty()) {
            *present = true;
            return QString::fromUtf8(QByteArray::fromBase64(b64));
        }
    }
    if (incoming.contains(rawKey)) {
        *present = true;
        const QVariant raw = incoming.value(rawKey);
        return raw.metaType().id() == QMetaType::QStringList ? raw.toStringList().join(QLatin1Char(','))
                                                             : raw.toString().trimmed();
    }
    return QString();
}

struct MergeResult {
    bool ok = false;
    int skipped = 0;
    int customHosts = 0;
};

MergeResult applySettingsMerge(QSettings *dest, const QString &path)
{
    MergeResult result;
    QSettings incoming(path, QSettings::IniFormat);
    incoming.sync();
    const QStringList keys = incoming.allKeys();
    if (incoming.status() != QSettings::NoError || !looksLikeSettings(keys))
        return result;
    const QStringList destKeys = dest->allKeys();
    const QSet<QString> existing(destKeys.cbegin(), destKeys.cend());
    // Keep keys this version already has. The file only overwrites keys it contains.
    for (const QString &key : keys) {
        bool secretKey = false;
        for (const QString &secret : kSecretKeys) {
            if (key == secret || key.startsWith(secret + QLatin1Char('_')))
                secretKey = true;
        }
        if (secretKey)
            continue;
        const QVariant value = incoming.value(key);
        const auto known = knownKeys().constFind(key);
        bool accept = false;
        if (known != knownKeys().constEnd())
            accept = valueFits(known.value(), value);
        else if (isKnownGroupKey(key) || existing.contains(key))
            accept = valueFits(KeyKind::Text, value);
        if (!accept) {
            ++result.skipped;
            qWarning() << "Settings restore: skipped unexpected key" << key;
            continue;
        }
        dest->setValue(key, value);
    }
    // Passwords: one consistent plain pair per secret. Any device-bound _SEC token on this
    // install is dropped so the restored value wins; process_settings() re-protects it on start.
    for (const QString &secret : kSecretKeys) {
        bool present = false;
        const QString value = incomingSecret(incoming, secret, &present);
        if (!present)
            continue;
        dest->remove(secret + QStringLiteral("_SEC"));
        if (value.isEmpty()) {
            dest->remove(secret);
            dest->remove(secret + QStringLiteral("_B64"));
        } else {
            dest->setValue(secret, value);
            dest->setValue(secret + QStringLiteral("_B64"), QString::fromLatin1(value.toUtf8().toBase64()));
        }
    }
    if (incoming.contains(QStringLiteral("LOCALHOSTS"))) {
        const QVariant hosts = incoming.value(QStringLiteral("LOCALHOSTS"));
        const QString text = hosts.metaType().id() == QMetaType::QStringList ? hosts.toStringList().join(QLatin1Char(','))
                                                                             : hosts.toString();
        for (const QString &line : text.split(QLatin1Char('\n'))) {
            if (!line.trimmed().isEmpty())
                ++result.customHosts;
        }
    }
    dest->sync();
    result.ok = dest->status() == QSettings::NoError;
    return result;
}

QString restoredMessage(const MergeResult &r)
{
    QString text = QStringLiteral("Restored. Settings already in this version were kept.");
    if (r.customHosts > 0)
        text += QStringLiteral(" The file added %1 custom host entr%2: check them under Custom hosts.")
                    .arg(r.customHosts).arg(r.customHosts == 1 ? QStringLiteral("y") : QStringLiteral("ies"));
    if (r.skipped > 0)
        text += QStringLiteral(" %1 unrecognised entr%2 ignored.")
                    .arg(r.skipped).arg(r.skipped == 1 ? QStringLiteral("y was") : QStringLiteral("ies were"));
    return text + QStringLiteral(" Starting the app again.");
}

const QString kExportNotice = QStringLiteral(
    "Exported a copy. It includes your saved passwords in readable form, so keep it private. The settings in the app are unchanged.");

void restartApplication()
{
#ifdef Q_OS_ANDROID
    QTimer::singleShot(400, []() {
        const QJniObject context(QNativeInterface::QAndroidApplication::context());
        QJniObject::callStaticMethod<void>(
            "org/dudetronics/droidstar/PlatformBridge",
            "restartApp",
            "(Landroid/content/Context;)V",
            context.object<jobject>());
    });
#elif !defined(Q_OS_IOS)
    QTimer::singleShot(400, []() {
        QStringList args = QCoreApplication::arguments();
        if (!args.isEmpty())
            args.removeFirst();
        QProcess::startDetached(QCoreApplication::applicationFilePath(), args);
        QCoreApplication::quit();
    });
#endif
}

#ifdef Q_OS_ANDROID
QPointer<DroidStar> s_configOwner;
int s_activeGen = 0;

void jniConfigDone(JNIEnv *env, jclass, jboolean ok, jstring kind)
{
    QString mode;
    if (kind) {
        const char *chars = env->GetStringUTFChars(kind, nullptr);
        mode = QString::fromUtf8(chars ? chars : "");
        if (chars)
            env->ReleaseStringUTFChars(kind, chars);
    }
    DroidStar *owner = s_configOwner.data();
    if (!owner)
        return;
    const bool success = ok == JNI_TRUE;
    const int gen = s_activeGen;
    QMetaObject::invokeMethod(owner, [owner, success, mode, gen]() {
        if (s_configOwner.data() != owner)
            return;
        owner->complete_config_transfer(gen, success, mode);
    }, Qt::QueuedConnection);
}

void ensureConfigNative()
{
    static bool registered = false;
    if (registered)
        return;
    const JNINativeMethod method = {
        "nativeConfigTransferDone",
        "(ZLjava/lang/String;)V",
        reinterpret_cast<void *>(jniConfigDone)
    };
    QJniEnvironment env;
    registered = env.registerNativeMethods("org/dudetronics/droidstar/PlatformBridge", &method, 1);
}

QString transferPath(const QString &leaf)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(dir);
    return dir + QLatin1Char('/') + leaf;
}

bool beginPicker(DroidStar *self, int gen, const QString &mode, const QString &path)
{
    ensureConfigNative();
    s_configOwner = self;
    s_activeGen = gen;
    const QJniObject context(QNativeInterface::QAndroidApplication::context());
    if (!context.isValid())
        return false;
    QJniObject::callStaticMethod<void>(
        "org/dudetronics/droidstar/PlatformBridge",
        "beginConfigTransfer",
        "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;)V",
        context.object<jobject>(),
        QJniObject::fromString(mode).object<jstring>(),
        QJniObject::fromString(path).object<jstring>());
    QJniEnvironment env;
    return !env.checkAndClearExceptions();
}
#endif

} // namespace

// Builds a portable copy of the settings. Passwords are written as plain BMPASSWORD /
// BMPASSWORD_B64 pairs: the protected _SEC tokens only open on this device, so a backup
// holding them would restore without passwords. The live settings file is never modified.
bool DroidStar::write_settings_export(const QString &path)
{
    m_settings->sync();
    const QStringList keys = m_settings->allKeys();
    if (keys.isEmpty())
        return false;
    QFile::remove(path);
    {
        QSettings out(path, QSettings::IniFormat);
        for (const QString &key : keys) {
            if (key.endsWith(QLatin1String("_SEC")))
                continue;
            out.setValue(key, m_settings->value(key));
        }
        const QList<QPair<QString, QString>> secrets = {
            { QStringLiteral("BMPASSWORD"), m_bm_password },
            { QStringLiteral("TGIFPASSWORD"), m_tgif_password },
            { QStringLiteral("ASLPASSWORD"), m_asl_password },
        };
        for (const auto &secret : secrets) {
            if (secret.second.isEmpty()) {
                out.remove(secret.first);
                out.remove(secret.first + QStringLiteral("_B64"));
            } else {
                out.setValue(secret.first, secret.second);
                out.setValue(secret.first + QStringLiteral("_B64"), QString::fromLatin1(secret.second.toUtf8().toBase64()));
            }
        }
        out.sync();
        if (out.status() != QSettings::NoError)
            return false;
    }
    return QFileInfo(path).size() > 0;
}

void DroidStar::save_config()
{
#ifdef Q_OS_ANDROID
    const QString path = transferPath(QStringLiteral("droidstar-export.conf"));
    if (!write_settings_export(path)) {
        QFile::remove(path);
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("There are no settings to export yet."));
        return;
    }
    if (!start_config_picker(QStringLiteral("export"), path)) {
        QFile::remove(path);
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("Could not open the file picker."));
    }
#elif defined(Q_OS_IOS)
    emit config_transfer(QStringLiteral("failed"), QStringLiteral("Settings export is available on the Android and Windows builds."));
#else
    if (m_settings->allKeys().isEmpty()) {
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("There are no settings to export yet."));
        return;
    }

    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString dest = QFileDialog::getSaveFileName(
        nullptr,
        tr("Export settings"),
        docs + QLatin1String("/droidstar-settings.conf"),
        tr("DroidStar settings (*.conf);;All files (*)"));
    if (dest.isEmpty()) {
        emit config_transfer(QStringLiteral("cancelled"), QString());
        return;
    }
    if (!write_settings_export(dest)) {
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("Could not write the settings file."));
        return;
    }
    emit config_transfer(QStringLiteral("saved"), kExportNotice);
#endif
}

void DroidStar::restore_config()
{
#ifdef Q_OS_ANDROID
    const QString path = transferPath(QStringLiteral("droidstar-restore.conf"));
    QFile::remove(path);
    if (!start_config_picker(QStringLiteral("import"), path))
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("Could not open the file picker."));
#elif defined(Q_OS_IOS)
    emit config_transfer(QStringLiteral("failed"), QStringLiteral("Settings restore is available on the Android and Windows builds."));
#else
    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString path = QFileDialog::getOpenFileName(
        nullptr,
        tr("Restore settings"),
        docs,
        tr("DroidStar settings (*.conf);;All files (*)"));
    if (path.isEmpty()) {
        emit config_transfer(QStringLiteral("cancelled"), QString());
        return;
    }
    const MergeResult merged = applySettingsMerge(m_settings, path);
    if (!merged.ok) {
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("That file is not a DroidStar settings file."));
        return;
    }
    emit config_transfer(QStringLiteral("restored"), restoredMessage(merged));
    restartApplication();
#endif
}

void DroidStar::complete_config_transfer(int gen, bool ok, const QString &kind)
{
    if (gen != m_configTransferGen || !m_configPickerOpen)
        return;
    m_configPickerOpen = false;
    const bool exporting = kind == QLatin1String("export") || m_configTransferMode != QLatin1String("import");
    if (exporting) {
        // The cache copy holds readable passwords: never leave it behind.
        QFile::remove(m_configTransferPath);
    }
    if (kind == QLatin1String("cancel")) {
        QFile::remove(m_configTransferPath);
        emit config_transfer(QStringLiteral("cancelled"), QString());
        return;
    }
    if (exporting) {
        emit config_transfer(ok ? QStringLiteral("saved") : QStringLiteral("failed"),
                             ok ? kExportNotice : QStringLiteral("Could not write the settings file."));
        return;
    }
    if (!ok) {
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("Could not read that file."));
        return;
    }

    const MergeResult merged = applySettingsMerge(m_settings, m_configTransferPath);
    QFile::remove(m_configTransferPath);
    if (!merged.ok) {
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("That file is not a DroidStar settings file."));
        return;
    }
    emit config_transfer(QStringLiteral("restored"), restoredMessage(merged));
    restartApplication();
}

#ifdef Q_OS_ANDROID
bool DroidStar::start_config_picker(const QString &mode, const QString &path)
{
    m_configTransferMode = mode;
    m_configTransferPath = path;
    m_configPickerOpen = true;
    const int gen = ++m_configTransferGen;
    auto *conn = new QMetaObject::Connection;
    *conn = QObject::connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
                             [this, gen, conn](Qt::ApplicationState state) {
        if (state != Qt::ApplicationActive)
            return;
        QObject::disconnect(*conn);
        delete conn;
        QTimer::singleShot(800, this, [this, gen]() {
            if (!m_configPickerOpen || m_configTransferGen != gen)
                return;
            m_configPickerOpen = false;
            if (m_configTransferMode == QLatin1String("export"))
                QFile::remove(m_configTransferPath);
            emit config_transfer(QStringLiteral("cancelled"), QString());
        });
    });
    if (beginPicker(this, gen, mode, path))
        return true;
    m_configPickerOpen = false;
    QObject::disconnect(*conn);
    delete conn;
    return false;
}
#endif
