#!/usr/bin/env bash
# Copy the freshly built Windows EXE into dist/DigiSpot-Talk-<ver>-windows-x64/
# (the package of record), then rebuild the .zip from that directory and write
# a sha256sum-compatible .sha256 file next to it.
set -euo pipefail
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
ver=$("$root/scripts/version.sh")

exe=$root/build/windows/release/DigiSpotTalk.exe
dist=$root/dist/DigiSpot-Talk-$ver-windows-x64
zip=$root/dist/DigiSpot-Talk-$ver-windows-x64.zip

if [ ! -f "$exe" ]; then
    echo "Missing $exe — build Windows first." >&2
    exit 1
fi
if [ ! -d "$dist" ]; then
    echo "Missing $dist — run a full windeployqt package once before staging." >&2
    exit 1
fi

# Only the EXE is refreshed here, so the folder's Qt DLLs must come from the same
# Qt kit the EXE was built with (e.g. a Qt 6.11 EXE cannot run on Qt 6.6 DLLs).
qmake_line=$(grep -m1 -E '^QMAKE[[:space:]]*=' "$root/build/windows/Makefile.Release" 2>/dev/null | tr -d '\r' || true)
qt_bin_win=${qmake_line#*= }
qt_bin_win=${qt_bin_win%\\qmake.exe}
qt_bin=$(printf '%s' "$qt_bin_win" | sed -e 's#^[Zz]:##' -e 's#\\#/#g')
if [ -n "$qt_bin" ] && [ -f "$qt_bin/Qt6Core.dll" ] && [ -f "$dist/Qt6Core.dll" ]; then
    if ! cmp -s "$qt_bin/Qt6Core.dll" "$dist/Qt6Core.dll"; then
        echo "$dist holds Qt DLLs from a different kit than $qt_bin." >&2
        echo "Re-run the full package (scripts/build-windows.ps1 / windeployqt) instead of staging." >&2
        exit 1
    fi
else
    echo "Warning: could not confirm the Qt kit of $dist; make sure its DLLs match the EXE." >&2
fi

cp -f "$exe" "$dist/DigiSpotTalk.exe"
cp -f "$root/LICENSE" "$dist/LICENSE.txt"
cp -f "$root/THIRD_PARTY_NOTICES.md" "$dist/THIRD_PARTY_NOTICES.md"
rm -f "$zip" "$zip.sha256"
( cd "$root/dist" && zip -qr "DigiSpot-Talk-$ver-windows-x64.zip" "DigiSpot-Talk-$ver-windows-x64" )
( cd "$root/dist" && sha256sum "DigiSpot-Talk-$ver-windows-x64.zip" > "DigiSpot-Talk-$ver-windows-x64.zip.sha256" )

setup=$root/dist/DigiSpot-Talk-$ver-windows-x64-setup.exe
if [ -f "$setup" ]; then
    ( cd "$root/dist" && sha256sum "$(basename "$setup")" > "$(basename "$setup").sha256" )
fi

echo "Staged: $dist/DigiSpotTalk.exe"
echo "Zip:    $zip"
sha256sum "$dist/DigiSpotTalk.exe"
cat "$zip.sha256"
