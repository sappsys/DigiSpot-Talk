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

#ifndef SECRETSTORE_H
#define SECRETSTORE_H

#include <QString>

// Platform protection for saved passwords (BM / TGIF hotspot, ASL portal).
//
// seal() turns a secret into a token that is safe to keep in the settings file:
//   Android  "ak1:<base64>"  AES-256-GCM with a non-exportable Android Keystore key
//   Windows  "dp1:<base64>"  DPAPI (CryptProtectData), bound to the Windows user
//   Apple    "kc1:"          the secret itself lives in the Keychain under `name`
// Elsewhere isAvailable() is false and callers keep their plaintext fallback.
//
// Tokens are bound to this device / user. They do not survive a move to another device,
// so callers must always be able to fall back to asking the user again.
namespace SecretStore {

bool isAvailable();

// Returns an empty string on failure.
QString seal(const QString &name, const QString &secret);

// Sets *ok to false when the token cannot be opened (wrong device, key lost, corrupt).
QString open(const QString &name, const QString &token, bool *ok);

// Removes any platform-side copy kept for `name` (Keychain item). Tokens in settings are
// removed by the caller.
void discard(const QString &name);

} // namespace SecretStore

#endif // SECRETSTORE_H
