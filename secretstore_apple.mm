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

// Keychain backend for SecretStore on iOS and macOS. The settings file only keeps the
// marker "kc1:"; the secret is a generic-password item, this-device-only, readable after
// first unlock so background reconnects still work.

#include "secretstore.h"

#import <Foundation/Foundation.h>
#import <Security/Security.h>

namespace {

NSString *const kService = @"org.dudetronics.droidstar.settings";
const char kKeychainToken[] = "kc1:";

NSMutableDictionary *baseQuery(const QString &name)
{
    NSMutableDictionary *q = [NSMutableDictionary dictionary];
    q[(__bridge id)kSecClass] = (__bridge id)kSecClassGenericPassword;
    q[(__bridge id)kSecAttrService] = kService;
    q[(__bridge id)kSecAttrAccount] = name.toNSString();
    return q;
}

} // namespace

namespace SecretStore {

bool isAvailable()
{
    return true;
}

QString seal(const QString &name, const QString &secret)
{
    @autoreleasepool {
        NSData *data = [secret.toNSString() dataUsingEncoding:NSUTF8StringEncoding];
        if (!data)
            return QString();
        NSMutableDictionary *query = baseQuery(name);
        NSDictionary *update = @{
            (__bridge id)kSecValueData: data,
            (__bridge id)kSecAttrAccessible: (__bridge id)kSecAttrAccessibleAfterFirstUnlockThisDeviceOnly,
        };
        OSStatus status = SecItemUpdate((__bridge CFDictionaryRef)query, (__bridge CFDictionaryRef)update);
        if (status == errSecItemNotFound) {
            [query addEntriesFromDictionary:update];
            status = SecItemAdd((__bridge CFDictionaryRef)query, nullptr);
        }
        return status == errSecSuccess ? QString::fromLatin1(kKeychainToken) : QString();
    }
}

QString open(const QString &name, const QString &token, bool *ok)
{
    if (ok)
        *ok = false;
    if (token != QLatin1String(kKeychainToken))
        return QString();
    @autoreleasepool {
        NSMutableDictionary *query = baseQuery(name);
        query[(__bridge id)kSecReturnData] = @YES;
        query[(__bridge id)kSecMatchLimit] = (__bridge id)kSecMatchLimitOne;
        CFTypeRef result = nullptr;
        const OSStatus status = SecItemCopyMatching((__bridge CFDictionaryRef)query, &result);
        if (status != errSecSuccess || !result)
            return QString();
        // Plain CF access works with and without ARC (macOS builds without -fobjc-arc).
        if (CFGetTypeID(result) != CFDataGetTypeID()) {
            CFRelease(result);
            return QString();
        }
        const CFDataRef data = static_cast<CFDataRef>(result);
        const QString plain = QString::fromUtf8(reinterpret_cast<const char *>(CFDataGetBytePtr(data)),
                                                int(CFDataGetLength(data)));
        CFRelease(result);
        if (ok)
            *ok = true;
        return plain;
    }
}

void discard(const QString &name)
{
    @autoreleasepool {
        SecItemDelete((__bridge CFDictionaryRef)baseQuery(name));
    }
}

} // namespace SecretStore
