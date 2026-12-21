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

#include "secretstore.h"

#include <QByteArray>
#include <QtGlobal>

#if defined(Q_OS_ANDROID)
#include <QJniEnvironment>
#include <QJniObject>
#elif defined(Q_OS_WIN)
#include <windows.h>
#include <wincrypt.h>
#endif

// Apple platforms use secretstore_apple.mm instead of this file.
#if !defined(Q_OS_IOS) && !defined(Q_OS_MACOS)

namespace {
#if defined(Q_OS_ANDROID)
const char kAndroidPrefix[] = "ak1:";
const char kJavaClass[] = "org/dudetronics/droidstar/SecretStore";
#elif defined(Q_OS_WIN)
const char kDpapiPrefix[] = "dp1:";

QByteArray entropyFor(const QString &name)
{
    return QByteArrayLiteral("DroidStar/") + name.toUtf8();
}
#endif
} // namespace

namespace SecretStore {

bool isAvailable()
{
#if defined(Q_OS_ANDROID) || defined(Q_OS_WIN)
    return true;
#else
    return false;
#endif
}

QString seal(const QString &name, const QString &secret)
{
#if defined(Q_OS_ANDROID)
    Q_UNUSED(name);
    const QJniObject token = QJniObject::callStaticObjectMethod(
        kJavaClass, "encrypt", "(Ljava/lang/String;)Ljava/lang/String;",
        QJniObject::fromString(secret).object<jstring>());
    QJniEnvironment env;
    if (env.checkAndClearExceptions() || !token.isValid())
        return QString();
    const QString body = token.toString();
    return body.isEmpty() ? QString() : QLatin1String(kAndroidPrefix) + body;
#elif defined(Q_OS_WIN)
    QByteArray plain = secret.toUtf8();
    QByteArray entropy = entropyFor(name);
    DATA_BLOB in { DWORD(plain.size()), reinterpret_cast<BYTE *>(plain.data()) };
    DATA_BLOB ent { DWORD(entropy.size()), reinterpret_cast<BYTE *>(entropy.data()) };
    DATA_BLOB out {};
    const BOOL ok = CryptProtectData(&in, L"DroidStar", &ent, nullptr, nullptr,
                                     CRYPTPROTECT_UI_FORBIDDEN, &out);
    plain.fill('\0');
    if (!ok)
        return QString();
    const QByteArray blob(reinterpret_cast<const char *>(out.pbData), int(out.cbData));
    LocalFree(out.pbData);
    return QLatin1String(kDpapiPrefix) + QString::fromLatin1(blob.toBase64());
#else
    Q_UNUSED(name);
    Q_UNUSED(secret);
    return QString();
#endif
}

QString open(const QString &name, const QString &token, bool *ok)
{
    if (ok)
        *ok = false;
#if defined(Q_OS_ANDROID)
    Q_UNUSED(name);
    if (!token.startsWith(QLatin1String(kAndroidPrefix)))
        return QString();
    const QJniObject plain = QJniObject::callStaticObjectMethod(
        kJavaClass, "decrypt", "(Ljava/lang/String;)Ljava/lang/String;",
        QJniObject::fromString(token.mid(int(sizeof(kAndroidPrefix)) - 1)).object<jstring>());
    QJniEnvironment env;
    if (env.checkAndClearExceptions() || !plain.isValid())
        return QString();
    if (ok)
        *ok = true;
    return plain.toString();
#elif defined(Q_OS_WIN)
    if (!token.startsWith(QLatin1String(kDpapiPrefix)))
        return QString();
    QByteArray blob = QByteArray::fromBase64(token.mid(int(sizeof(kDpapiPrefix)) - 1).toLatin1());
    QByteArray entropy = entropyFor(name);
    DATA_BLOB in { DWORD(blob.size()), reinterpret_cast<BYTE *>(blob.data()) };
    DATA_BLOB ent { DWORD(entropy.size()), reinterpret_cast<BYTE *>(entropy.data()) };
    DATA_BLOB out {};
    if (!CryptUnprotectData(&in, nullptr, &ent, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out))
        return QString();
    const QString plain = QString::fromUtf8(reinterpret_cast<const char *>(out.pbData), int(out.cbData));
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);
    if (ok)
        *ok = true;
    return plain;
#else
    Q_UNUSED(name);
    Q_UNUSED(token);
    return QString();
#endif
}

void discard(const QString &name)
{
    Q_UNUSED(name);
}

} // namespace SecretStore

#endif // !Q_OS_IOS && !Q_OS_MACOS
