#!/usr/bin/env bash
# Rebuild the bundled Android OpenSSL (third_party/android_openssl/arm64-v8a).
#
# Qt for Android loads OpenSSL as libcrypto_3.so / libssl_3.so. Prebuilt KDAB
# binaries were stuck on the end-of-life 3.1 branch, so we build an OpenSSL LTS
# release ourselves, using KDAB's ssl_3.patch (shlib_variant "_3" without
# renaming the symbol versions) and 16 KB page alignment for Android 15+.
#
# Usage: scripts/build-openssl-android.sh [version]   (default below)
set -euo pipefail

OPENSSL_VERSION=${1:-3.5.10}
OPENSSL_SHA256=${OPENSSL_SHA256:-809c73022dfbda5dc7c6c6908cb838d59cbbace61c02f4e6b5cbf0b3c456ca03}
ANDROID_API=31   # matches ANDROID_MIN_SDK_VERSION in DigiSpotTalk.pro

root=$(cd -- "$(dirname "$0")/.." && pwd)
: "${ANDROID_SDK_ROOT:=/opt/android-sdk}"
: "${ANDROID_NDK_ROOT:=$ANDROID_SDK_ROOT/ndk/27.2.12479018}"
export ANDROID_NDK_ROOT
export PATH="$ANDROID_NDK_ROOT/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH"

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"

tarball=openssl-$OPENSSL_VERSION.tar.gz
curl -fsSL -o "$tarball" "https://github.com/openssl/openssl/releases/download/openssl-$OPENSSL_VERSION/$tarball"
echo "$OPENSSL_SHA256  $tarball" | sha256sum -c -
tar xzf "$tarball"
cd "openssl-$OPENSSL_VERSION"

# KDAB android_openssl ssl_3.patch (MIT): produce libssl_3.so / libcrypto_3.so
# while keeping the standard OPENSSL_3.x symbol version names Qt links against.
patch -p0 <<'PATCH'
--- Configurations/15-android.conf
+++ Configurations/15-android.conf
@@ -192,6 +192,7 @@
         bin_lflags       => "-pie",
         enable           => [ ],
         shared_extension => ".so",
+        shlib_variant => "_3",
     },
     "android-arm" => {
         ################################################################
--- util/mkdef.pl
+++ util/mkdef.pl
@@ -258,14 +258,14 @@
             print <<"_____";
 }${prevversion_s};
 _____
-            $prevversion_s = " OPENSSL${SO_VARIANT}_$thisversion";
+            $prevversion_s = " OPENSSL_$thisversion";
             $thisversion = '';  # Trigger start of next section
         }
         unless ($thisversion) {
             $indent = 0;
             $thisversion = $_->version();
             $currversion_s = '';
-            $currversion_s = "OPENSSL${SO_VARIANT}_$thisversion "
+            $currversion_s = "OPENSSL_$thisversion "
                 if $thisversion ne '*';
             print <<"_____";
 ${currversion_s}{
PATCH

./Configure shared android-arm64 -U__ANDROID_API__ -D__ANDROID_API__=$ANDROID_API \
    no-tests no-docs -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384
make depend >/dev/null
make -j"$(nproc)" SHLIB_VERSION_NUMBER= build_libs

out=$root/third_party/android_openssl/arm64-v8a
mkdir -p "$out"
for lib in libcrypto_3.so libssl_3.so; do
    llvm-strip --strip-unneeded -o "$out/$lib" "$lib"
    align=$(llvm-readelf -lW "$out/$lib" | awk '/LOAD/{print $NF}' | sort -u)
    [ "$align" = "0x4000" ] || { echo "$lib: LOAD alignment $align, expected 0x4000" >&2; exit 1; }
done
ver_line=$(strings "$out/libcrypto_3.so" | grep -E "^OpenSSL $OPENSSL_VERSION" || true)
[ -n "$ver_line" ] || { echo "libcrypto_3.so does not report OpenSSL $OPENSSL_VERSION" >&2; exit 1; }
echo "${ver_line%%$'\n'*}"
( cd "$out" && sha256sum libcrypto_3.so libssl_3.so )
echo "Installed OpenSSL $OPENSSL_VERSION into $out. Update third_party/VERSIONS."
