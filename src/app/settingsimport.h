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
#ifndef SETTINGSIMPORT_H
#define SETTINGSIMPORT_H

// Merging an exported settings file into the live settings (configbackup.cpp). Files exported
// by DroidStar use the same keys, so they import too; tests/tst_codecs.cpp guards that.

#include <QDebug>
#include <QHash>
#include <QSet>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariant>

namespace SettingsImport {

inline const QStringList kSecretKeys = {
    QStringLiteral("BMPASSWORD"),
    QStringLiteral("TGIFPASSWORD"),
    QStringLiteral("ASLPASSWORD"),
};

inline bool looksLikeSettings(const QStringList &keys)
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
inline const QHash<QString, KeyKind> &knownKeys()
{
    static const QHash<QString, KeyKind> keys = [] {
        QHash<QString, KeyKind> k;
        for (const char *key : {"MODE", "REFHOST", "DCSHOST", "XRFHOST", "YSFHOST", "FCSHOST", "DMRHOST",
                                "P25HOST", "NXDNHOST", "M17HOST", "IAXHOST", "MODULE", "CALLSIGN", "DMRLAT",
                                "DMRLONG", "DMRLOC", "DMRDESC", "DMRURL", "DMRPKGID", "DMROPTS", "MYCALL",
                                "URCALL", "RPTR1", "RPTR2", "USRTXT", "LOCALHOSTS", "PLAYBACK", "CAPTURE",
                                "TRANSCRIPTION_ENGINE", "TRANSCRIPTION_LANGUAGE", "TRANSCRIPTION_MODEL",
                                "VOCODER_DEVICE", "VOCODER_CHIP"})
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
inline bool isKnownGroupKey(const QString &key)
{
    return key.startsWith(QLatin1String("qso/")) || key.startsWith(QLatin1String("ui2026/"))
        || key.startsWith(QLatin1String("RecentTGIDs/"));
}

inline bool valueFits(KeyKind kind, const QVariant &value)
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

inline QString incomingSecret(QSettings &incoming, const QString &rawKey, bool *present)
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

inline MergeResult applySettingsMerge(QSettings *dest, const QString &path)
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

} // namespace SettingsImport

#endif // SETTINGSIMPORT_H
