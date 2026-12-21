#!/usr/bin/env bash
# Verify that every place that shows or embeds the product version agrees with
# DigiSpotTalk.pro (DIGISPOTTALK_UPSTREAM_VERSION + DIGISPOTTALK_LETTER). Run before tagging a
# release and in CI. Exits non-zero on the first class of mismatch it finds.
set -euo pipefail
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$root"

ver=$(scripts/version.sh)
code=$(scripts/version.sh --code)
fail=0
err() { echo "check-versions: $*" >&2; fail=1; }

echo "DigiSpotTalk.pro -> $ver (code $code)"

# 1. DigiSpotTalk.pro must not carry a second, hand-written version.
if grep -nE '^(win32|android):.*(APP_VERSION|VERSION_NAME|VERSION_CODE|VERSION)[^_A-Z].*[0-9]+\.[0-9]+\.[0-9]+' DigiSpotTalk.pro; then
    err "hard-coded version literal in DigiSpotTalk.pro (derive it from DIGISPOTTALK_VERSION)"
fi
if grep -nE '^android:ANDROID_VERSION_CODE[[:space:]]*=[[:space:]]*[0-9]' DigiSpotTalk.pro; then
    err "hard-coded ANDROID_VERSION_CODE in DigiSpotTalk.pro"
fi

# 2. Installer: version must come from the command line (/DMyAppVersion=...).
if grep -nE '^#define[[:space:]]+MyAppVersion[[:space:]]+"[0-9]' windows/installer/DigiSpotTalk.iss; then
    err "windows/installer/DigiSpotTalk.iss hard-codes MyAppVersion; pass /DMyAppVersion=$ver to ISCC"
fi

# 3. Build scripts must not fall back to a stale version.
if grep -nE '(ver|\$ver)[[:space:]]*=[[:space:]]*"?0\.[0-9]+\.[0-9]+[a-z]?"?' scripts/*.sh scripts/*.ps1 | grep -v 'check-versions.sh'; then
    err "a build script contains a fallback version literal"
fi

# 4. Both changelogs must mention the current letter (Unreleased note or a heading).
for f in CHANGELOG-Android.md CHANGELOG-Windows.md; do
    if ! grep -qF "$ver" "$f"; then
        err "$f does not mention $ver"
    fi
done

# 5. If a deployment settings file exists from a previous qmake run, it must agree.
for j in build/android/android-DigiSpotTalk-deployment-settings.json build/verify-android/android-DigiSpotTalk-deployment-settings.json; do
    [ -f "$j" ] || continue
    jn=$(sed -n 's/.*"android-version-name": *"\([^"]*\)".*/\1/p' "$j")
    jc=$(sed -n 's/.*"android-version-code": *"\([^"]*\)".*/\1/p' "$j")
    if [ "$jn" != "$ver" ] || [ "$jc" != "$code" ]; then
        echo "check-versions: note: $j is stale ($jn/$jc); re-run qmake" >&2
    fi
done

if [ "$fail" -ne 0 ]; then
    exit 1
fi
echo "Versions consistent: $ver ($code)"
