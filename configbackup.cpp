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
#include "settingsimport.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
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
#else
#include <QFileDialog>
#endif

using SettingsImport::MergeResult;
using SettingsImport::applySettingsMerge;

namespace {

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
            "io/github/sappsys/digispottalk/PlatformBridge",
            "restartApp",
            "(Landroid/content/Context;)V",
            context.object<jobject>());
    });
#else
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
QPointer<DigiSpotTalk> s_configOwner;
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
    DigiSpotTalk *owner = s_configOwner.data();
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
    registered = env.registerNativeMethods("io/github/sappsys/digispottalk/PlatformBridge", &method, 1);
}

QString transferPath(const QString &leaf)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(dir);
    return dir + QLatin1Char('/') + leaf;
}

bool beginPicker(DigiSpotTalk *self, int gen, const QString &mode, const QString &path)
{
    ensureConfigNative();
    s_configOwner = self;
    s_activeGen = gen;
    const QJniObject context(QNativeInterface::QAndroidApplication::context());
    if (!context.isValid())
        return false;
    QJniObject::callStaticMethod<void>(
        "io/github/sappsys/digispottalk/PlatformBridge",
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
bool DigiSpotTalk::write_settings_export(const QString &path)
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

void DigiSpotTalk::save_config()
{
#ifdef Q_OS_ANDROID
    const QString path = transferPath(QStringLiteral("digispot-talk-export.conf"));
    if (!write_settings_export(path)) {
        QFile::remove(path);
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("There are no settings to export yet."));
        return;
    }
    if (!start_config_picker(QStringLiteral("export"), path)) {
        QFile::remove(path);
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("Could not open the file picker."));
    }
#else
    if (m_settings->allKeys().isEmpty()) {
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("There are no settings to export yet."));
        return;
    }

    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString dest = QFileDialog::getSaveFileName(
        nullptr,
        tr("Export settings"),
        docs + QLatin1String("/digispot-talk-settings.conf"),
        tr("DigiSpot Talk settings (*.conf);;All files (*)"));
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

void DigiSpotTalk::restore_config()
{
#ifdef Q_OS_ANDROID
    const QString path = transferPath(QStringLiteral("digispot-talk-restore.conf"));
    QFile::remove(path);
    if (!start_config_picker(QStringLiteral("import"), path))
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("Could not open the file picker."));
#else
    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString path = QFileDialog::getOpenFileName(
        nullptr,
        tr("Restore settings"),
        docs,
        tr("DigiSpot Talk settings (*.conf);;All files (*)"));
    if (path.isEmpty()) {
        emit config_transfer(QStringLiteral("cancelled"), QString());
        return;
    }
    const MergeResult merged = applySettingsMerge(m_settings, path);
    if (!merged.ok) {
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("That file is not a DigiSpot Talk or DroidStar settings file."));
        return;
    }
    emit config_transfer(QStringLiteral("restored"), restoredMessage(merged));
    restartApplication();
#endif
}

void DigiSpotTalk::complete_config_transfer(int gen, bool ok, const QString &kind)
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
        emit config_transfer(QStringLiteral("failed"), QStringLiteral("That file is not a DigiSpot Talk or DroidStar settings file."));
        return;
    }
    emit config_transfer(QStringLiteral("restored"), restoredMessage(merged));
    restartApplication();
}

#ifdef Q_OS_ANDROID
bool DigiSpotTalk::start_config_picker(const QString &mode, const QString &path)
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
