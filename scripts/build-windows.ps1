# Build a self-contained Windows x64 folder under dist/.
# MinGW only: DigiSpotTalk.pro links MinGW import libraries (third_party/sherpa-onnx
# lib/win-x64/*.dll.a), -static-libgcc and -lz, none of which work with MSVC.
# Run on Windows (or under Wine) with the Qt 6.11.3 mingw_64 kit and the matching
# Qt MinGW toolchain (Tools\mingw1310_64) on PATH.
#
#   .\scripts\build-windows.ps1              # folder + zip + .sha256 files
#   .\scripts\build-windows.ps1 -Installer   # also compile the Inno Setup installer
param(
    [string]$QtDir = $env:QT_DIR,
    [switch]$Installer,
    [string]$Iscc = $env:ISCC
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
Set-Location $root

# --- Version: derived from DigiSpotTalk.pro, same rules as scripts/version.sh -------
$pro = Get-Content (Join-Path $root "DigiSpotTalk.pro")
$upLine = $pro | Where-Object { $_ -match '^DIGISPOTTALK_UPSTREAM_VERSION\s*=\s*(\S+)' } | Select-Object -First 1
if (-not $upLine) { throw "DIGISPOTTALK_UPSTREAM_VERSION not found in DigiSpotTalk.pro" }
$null = $upLine -match '^DIGISPOTTALK_UPSTREAM_VERSION\s*=\s*(\S+)'; $upstream = $Matches[1]
$letterLine = $pro | Where-Object { $_ -match '^DIGISPOTTALK_LETTER\s*=\s*([a-z])\s*$' } | Select-Object -First 1
if (-not $letterLine) { throw "DIGISPOTTALK_LETTER (a..z) not found in DigiSpotTalk.pro" }
$null = $letterLine -match '^DIGISPOTTALK_LETTER\s*=\s*([a-z])'; $letter = $Matches[1]
$ver = "$upstream$letter"
Write-Host "Building DigiSpot Talk $ver for Windows x64 (MinGW)"

# --- Qt kit: MinGW only ---------------------------------------------------------
if (-not $QtDir) {
    foreach ($c in @("C:\Qt\6.11.3\mingw_64", "Z:\opt\Qt\6.11.3\mingw_64")) {
        if (Test-Path (Join-Path $c "bin\qmake.exe")) { $QtDir = $c; break }
    }
}
if (-not $QtDir -or -not (Test-Path (Join-Path $QtDir "bin\qmake.exe"))) {
    throw "Set QT_DIR to the Qt 6.11.3 MinGW x64 kit (e.g. C:\Qt\6.11.3\mingw_64). MSVC kits are not supported."
}
if ($QtDir -match 'msvc') {
    throw "QT_DIR points at an MSVC kit ($QtDir). DigiSpotTalk.pro links MinGW-only libraries; use the mingw_64 kit."
}

$qmake = Join-Path $QtDir "bin\qmake.exe"
$windeployqt = Join-Path $QtDir "bin\windeployqt.exe"
$mingwMake = Get-Command mingw32-make -ErrorAction SilentlyContinue
if (-not $mingwMake) {
    throw "mingw32-make not found. Add Qt's Tools\mingw1310_64\bin to PATH."
}

$build = Join-Path $root "build\windows"
New-Item -ItemType Directory -Force -Path $build | Out-Null
Set-Location $build

& $qmake (Join-Path $root "DigiSpotTalk.pro") -spec win32-g++ "CONFIG+=release"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& mingw32-make -j$env:NUMBER_OF_PROCESSORS
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$exe = Get-ChildItem -Path $build -Filter "DigiSpotTalk.exe" -Recurse | Select-Object -First 1
if (-not $exe) { throw "DigiSpotTalk.exe not found under $build" }

$dist = Join-Path $root "dist\DigiSpot-Talk-$ver-windows-x64"
if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }
New-Item -ItemType Directory -Force -Path $dist | Out-Null
Copy-Item $exe.FullName (Join-Path $dist "DigiSpotTalk.exe")

& $windeployqt --release --qmldir (Join-Path $root "ui2026") --compiler-runtime (Join-Path $dist "DigiSpotTalk.exe")
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# Neural TX clarity (sherpa-onnx / onnxruntime). Linked at build time; ship beside the EXE.
$sherpaLib = Join-Path $root "third_party\sherpa-onnx\lib\win-x64"
foreach ($dll in @(
    "sherpa-onnx-c-api.dll",
    "onnxruntime.dll",
    "onnxruntime_providers_shared.dll"
)) {
    $src = Join-Path $sherpaLib $dll
    if (-not (Test-Path $src)) { throw "Missing $src (Neural AI runtime)" }
    Copy-Item $src (Join-Path $dist $dll) -Force
}

# Licence obligations: GPL-3.0 text plus third-party notices travel with the binaries.
Copy-Item (Join-Path $root "LICENSE") (Join-Path $dist "LICENSE.txt") -Force
Copy-Item (Join-Path $root "THIRD_PARTY_NOTICES.md") (Join-Path $dist "THIRD_PARTY_NOTICES.md") -Force

function Write-Sha256([string]$path) {
    $h = (Get-FileHash -Algorithm SHA256 -Path $path).Hash.ToLower()
    $name = Split-Path -Leaf $path
    # sha256sum format so `sha256sum -c` works on the published file.
    Set-Content -NoNewline -Encoding ascii -Path "$path.sha256" -Value "$h  $name`n"
    Write-Host "SHA-256 $name $h"
}

# Zip is always derived from the folder (folder is what we rsync / ship as the live package).
$zip = Join-Path $root "dist\DigiSpot-Talk-$ver-windows-x64.zip"
if (Test-Path $zip) { Remove-Item -Force $zip }
Compress-Archive -Path $dist -DestinationPath $zip -Force
Write-Sha256 $zip

if ($Installer) {
    if (-not $Iscc) {
        foreach ($c in @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe")) {
            if ($c -and (Test-Path $c)) { $Iscc = $c; break }
        }
    }
    if (-not $Iscc -or -not (Test-Path $Iscc)) { throw "ISCC.exe (Inno Setup 6) not found; set ISCC" }
    & $Iscc "/DMyAppVersion=$ver" (Join-Path $root "windows\installer\DigiSpotTalk.iss")
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    Write-Sha256 (Join-Path $root "dist\DigiSpot-Talk-$ver-windows-x64-setup.exe")
}

Write-Host "Windows package: $dist"
Write-Host "Windows zip:     $zip"
