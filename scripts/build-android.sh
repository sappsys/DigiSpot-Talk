#!/usr/bin/env bash
# Build the arm64 release APK. Requires Qt 6.11.3 Android, NDK 27.2, JDK 17,
# and android/release/signing.properties plus the release keystore.
# Output: dist/DigiSpot-Talk-<ver>-arm64.apk and dist/DigiSpot-Talk-<ver>-arm64.apk.sha256
#
#   UNSIGNED=1 scripts/build-android.sh   # CI / smoke build, no keystore needed
set -euo pipefail
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
: "${QT_ANDROID:=/opt/Qt/6.11.3/android_arm64_v8a}"
: "${QT_HOST:=/opt/Qt/6.11.3/gcc_64}"
: "${ANDROID_SDK_ROOT:=/opt/android-sdk}"
: "${ANDROID_NDK_ROOT:=$ANDROID_SDK_ROOT/ndk/27.2.12479018}"
: "${JAVA_HOME:=/usr/lib/jvm/java-17-openjdk-amd64}"
: "${UNSIGNED:=0}"
export ANDROID_SDK_ROOT ANDROID_NDK_ROOT JAVA_HOME
export PATH="$JAVA_HOME/bin:$ANDROID_SDK_ROOT/platform-tools:$PATH"
androiddeployqt=$QT_HOST/bin/androiddeployqt
if [ ! -x "$androiddeployqt" ]; then
    echo "Missing androiddeployqt: $androiddeployqt" >&2
    exit 1
fi

# Version and SDK level come only from DigiSpotTalk.pro (no fallbacks).
ver=$("$root/scripts/version.sh")
target_sdk=$("$root/scripts/version.sh" --target-sdk)
"$root/scripts/check-versions.sh"

# signing.properties is Java-properties syntax (key=value). Parse it as data; never
# source it, which would execute it as shell and break on $, quotes or spaces.
prop() {
    local v
    v=$(sed -n "s/^[[:space:]]*$1[[:space:]]*[=:][[:space:]]*//p" "$signing_props" | head -1 | tr -d '\r')
    if [ -z "$v" ]; then
        echo "$1 missing in $signing_props" >&2
        exit 1
    fi
    printf '%s' "$v"
}

sign_args=()
if [ "$UNSIGNED" != "1" ]; then
    signing_props=$root/android/release/signing.properties
    if [ ! -f "$signing_props" ]; then
        echo "Missing $signing_props (set UNSIGNED=1 for an unsigned build)" >&2
        exit 1
    fi
    storeFile=$(prop storeFile)
    keyAlias=$(prop keyAlias)
    case $storeFile in
        /*) keystore=$storeFile ;;
        *) keystore=$root/android/release/$storeFile ;;
    esac
    if [ ! -f "$keystore" ]; then
        echo "Missing keystore: $keystore" >&2
        exit 1
    fi
    # androiddeployqt reads these from the environment when --sign is given alone,
    # so the passwords never appear on a command line (ps / /proc/*/cmdline).
    QT_ANDROID_KEYSTORE_PATH=$keystore
    QT_ANDROID_KEYSTORE_ALIAS=$keyAlias
    QT_ANDROID_KEYSTORE_STORE_PASS=$(prop storePassword)
    QT_ANDROID_KEYSTORE_KEY_PASS=$(prop keyPassword)
    export QT_ANDROID_KEYSTORE_PATH QT_ANDROID_KEYSTORE_ALIAS \
           QT_ANDROID_KEYSTORE_STORE_PASS QT_ANDROID_KEYSTORE_KEY_PASS
    sign_args=(--sign)
fi

build=$root/build/android
mkdir -p "$build"

# Switching Qt kits (or NDKs) leaves objects and Qt jars from the old kit behind;
# androiddeployqt only copies jars that are newer than the ones already there, so
# a newer-dated old jar silently wins. Start clean whenever the toolchain changes.
toolchain="$QT_ANDROID|$ANDROID_NDK_ROOT"
toolchain_stamp=$build/.toolchain-stamp
if [ -f "$toolchain_stamp" ] && [ "$(cat "$toolchain_stamp")" != "$toolchain" ]; then
    echo "Toolchain changed: cleaning $build"
    find "$build" -mindepth 1 -maxdepth 1 -exec rm -rf {} +
fi
printf '%s\n' "$toolchain" > "$toolchain_stamp"
cd "$build"
"$QT_ANDROID/bin/qmake" "$root/DigiSpotTalk.pro" -spec android-clang CONFIG+=release

# qmake puts APP_VERSION into DEFINES, but make will not rebuild .o files when only
# those defines change. Invalidate objects when the Android letter version moves so
# About / get_software_build() cannot keep showing the previous letter.
stamp=$build/.app-version-stamp
if [ ! -f "$stamp" ] || [ "$(cat "$stamp")" != "$ver" ]; then
    echo "Version stamp $ver: rebuilding objects so APP_VERSION matches."
    find "$build" -maxdepth 1 \( -name '*.o' -o -name 'moc_*.cpp' -o -name 'libDigiSpotTalk_arm64-v8a.so' \) -delete
    printf '%s\n' "$ver" > "$stamp"
fi

make -j"$(nproc)"

# Gradle can package a stale copy of libDigiSpotTalk. Force the library that was
# just built into the APK tree before androiddeployqt packages it.
built_lib=$build/libDigiSpotTalk_arm64-v8a.so
apk_lib_dir=$build/android-build/libs/arm64-v8a
if [ ! -f "$built_lib" ]; then
    echo "Missing built library: $built_lib" >&2
    exit 1
fi
rm -rf "$build/android-build/build/intermediates/merged_native_libs" \
       "$build/android-build/build/intermediates/stripped_native_libs" \
       "$build/android-build/build/intermediates/dex" \
       "$build/android-build/build/intermediates/javac" 2>/dev/null || true
mkdir -p "$apk_lib_dir"
cp -f "$built_lib" "$apk_lib_dir/libDigiSpotTalk_arm64-v8a.so"
lib_hash=$(sha256sum "$built_lib" | awk '{print $1}')

# Licence notices travel inside the APK (assets/THIRD_PARTY_NOTICES.md, LICENSE).
mkdir -p "$build/android-build/assets"
cp -f "$root/THIRD_PARTY_NOTICES.md" "$build/android-build/assets/THIRD_PARTY_NOTICES.md"
cp -f "$root/LICENSE" "$build/android-build/assets/LICENSE"

"$androiddeployqt" \
    --input "$build/android-DigiSpotTalk-deployment-settings.json" \
    --output "$build/android-build" \
    --android-platform "android-$target_sdk" \
    --jdk "$JAVA_HOME" \
    --gradle \
    --release \
    "${sign_args[@]}"

mkdir -p "$root/dist"
if [ "$UNSIGNED" = "1" ]; then
    apk_src=$build/android-build/build/outputs/apk/release/android-build-release-unsigned.apk
    apk_dst=$root/dist/DigiSpot-Talk-$ver-arm64-unsigned.apk
else
    apk_src=$build/android-build/build/outputs/apk/release/android-build-release-signed.apk
    apk_dst=$root/dist/DigiSpot-Talk-$ver-arm64.apk
fi
cp -f "$apk_src" "$apk_dst"

if [ "$UNSIGNED" != "1" ]; then
    # Prove the published file carries a valid v2+ signature from the release key.
    build_tools=$(ls -d "$ANDROID_SDK_ROOT"/build-tools/* | sort -V | tail -1)
    "$build_tools/apksigner" verify --verbose --print-certs "$apk_dst" | grep -E 'Verified using|Signer #1 certificate (DN|SHA-256)'
fi

python3 - "$apk_dst" <<'PY'
import sys, zlib, zipfile
apk = sys.argv[1]
needles = (
    b"Android build - V",
    b"Modification Copyright (C) 2026 M8NLR",
    b"Available update",
    b"73 de M8NLR",
    b"https://github.com/sappsys/DigiSpot-Talk",
)
with zipfile.ZipFile(apk) as z:
    names = z.namelist()
    blob = b"".join(z.read(n) for n in names if n.endswith(".so"))
    if "assets/THIRD_PARTY_NOTICES.md" not in names:
        print("APK missing assets/THIRD_PARTY_NOTICES.md", file=sys.stderr)
        sys.exit(1)
    dbg = [n for n in names if "qmltooling" in n]
    if dbg:
        print("APK still contains QML debugger plugins:", ", ".join(dbg), file=sys.stderr)
        sys.exit(1)
# QML lives zlib-compressed inside the Qt resource blob.
inflated = bytearray(blob)
pos = 0
while True:
    pos = blob.find(b"\x78\xda", pos)
    if pos < 0:
        break
    try:
        inflated.extend(zlib.decompress(blob[pos:pos + 512 * 1024]))
    except zlib.error:
        pass
    pos += 1
missing = [n.decode() for n in needles if n not in inflated]
if missing:
    print("APK missing About/branding markers:", ", ".join(missing), file=sys.stderr)
    sys.exit(1)
print("About/branding markers OK")
PY

# sha256sum-compatible checksum published next to the APK (the in-app updater and
# users can check the download against it).
( cd "$root/dist" && sha256sum "$(basename "$apk_dst")" > "$(basename "$apk_dst").sha256" )

echo "APK: $apk_dst (built lib $lib_hash)"
cat "$apk_dst.sha256"
