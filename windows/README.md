# Windows packaging

Windows is a first-class target of this product tree, same idea as `android/`:
shared radio code (`src/`) and interface (`qml/`), with packaging and Windows-only glue living here.

## What you get

`scripts/build-windows.ps1` builds a **self-contained folder**:

```
dist/DigiSpot-Talk-<version>-windows-x64/
  DigiSpotTalk.exe
  Qt*.dll, platforms/, qml/, …   (via windeployqt)
  sherpa-onnx-c-api.dll, onnxruntime*.dll   (Neural AI TX clarity)
  LICENSE.txt, THIRD_PARTY_NOTICES.md       (licence notices)
```

That **folder** is the package of record (rsync it, run it, ship it). The build script also writes `dist/DigiSpot-Talk-<version>-windows-x64.zip` **from that folder** so the zip never drifts, plus `…zip.sha256` (sha256sum format) to publish beside it. With `-Installer` it also builds `dist/DigiSpot-Talk-<version>-windows-x64-setup.exe` and its `.sha256`. Users do not need Qt installed.

A single statically linked EXE is not planned.

## Requirements

- Qt 6.11.3 **MinGW 64-bit** kit (`mingw_64`) and Qt's MinGW 13.1 toolchain (`Tools\mingw1310_64\bin` on `PATH`)
- Windows 10 1809 or later to run the app (Qt 6.11 minimum)
- Matching Qt modules: Quick, Quick Controls 2, Network, Multimedia, Serial Port, Concurrent
- JDK is not required

**MSVC is not supported.** `DigiSpotTalk.pro` links MinGW import libraries (`third_party/sherpa-onnx/lib/win-x64/*.dll.a`), `-static-libgcc -static-libstdc++` and `-lz`; an MSVC kit would need `.lib` import libraries and a separate zlib. The build script refuses MSVC kits.

The build runs on Windows, or on Linux under Wine with the Windows Qt kit installed at `/opt/Qt/6.11.3/mingw_64` (Wine sees it as `Z:\opt\Qt\6.11.3\mingw_64`). Wine can compile and package, but Wine 6.x cannot *run* Qt 6.11 builds (missing Windows 10 APIs such as `GetProcessGroupAffinity`), so smoke-test the EXE on real Windows.

`scripts/stage-windows-dist.sh` only swaps the EXE into an existing dist folder; it refuses to run if that folder's Qt DLLs come from a different Qt kit (after a Qt upgrade, re-run the full package).

USB AMBE / MMDVM dongles use Qt SerialPort (same code path as nostar desktop). Install the dongle’s COM-port driver first; the device then appears under Settings → Audio & Devices, by its own name where it has one, and the vocoder choice is remembered.

## Build

From a Qt MinGW command prompt, in the repo root:

```powershell
.\scripts\build-windows.ps1            # folder + zip + .sha256
.\scripts\build-windows.ps1 -Installer # also the Inno Setup installer
```

Optional:

```powershell
$env:QT_DIR = "C:\Qt\6.11.3\mingw_64"
$env:ISCC   = "C:\Program Files (x86)\Inno Setup 6\ISCC.exe"
.\scripts\build-windows.ps1 -Installer
```

Output lands in `dist\DigiSpot-Talk-<version>-windows-x64\` first, then the matching `.zip` is built from that directory. After an incremental rebuild of `build/windows/release/DigiSpotTalk.exe`, `scripts/stage-windows-dist.sh` refreshes the existing folder, zip and checksums.

## Installer (optional)

1. Install [Inno Setup](https://jrsoftware.org/isinfo.php) 6
2. Run `scripts/build-windows.ps1 -Installer`, or compile by hand with the version from `DigiSpotTalk.pro`:
   `ISCC /DMyAppVersion=<version> windows\installer\DigiSpotTalk.iss` (get it with `bash scripts/version.sh`).
   The script refuses to compile without `MyAppVersion`, so it cannot drift from the app.

The installer's `AppId` is intentionally unchanged from earlier releases so new installers upgrade existing installs in place.

## Version and feature parity

Windows and Android always ship the same version, set once as `DIGISPOTTALK_VERSION` at the top of `DigiSpotTalk.pro` (`scripts/check-versions.sh` verifies everything derived from it). Record changes in [CHANGELOG.md](../CHANGELOG.md) and mark anything that applies to one platform only.

## In-app update

A few seconds after start the app looks at the GitHub releases and offers a newer version. "Update now" downloads `DigiSpot-Talk-<version>-windows-x64.zip`, checks its SHA-256, unpacks it with Windows' own `tar.exe` into `.update` inside the app folder, swaps the files (putting the old ones back if any step fails) and restarts. So the published zip must keep that name and contain a single folder with `DigiSpotTalk.exe` in it. If the app folder is not writable, the user is sent to the releases page.

## Not in the Windows build

- Bluetooth LE PTT buttons

Keyboard PTT, QSO Replay (WAV), BrandMeister scan, DMR SMS, settings export/restore, Neural AI TX clarity (GTCRN), and serial dongles are in scope. The build script copies sherpa-onnx / onnxruntime DLLs from `third_party/sherpa-onnx/lib/win-x64/` into the package.
