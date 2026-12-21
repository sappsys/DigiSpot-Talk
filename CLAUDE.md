# DroidStar — Claude Code Reference

Amateur-radio multi-mode digital voice client (Qt 6 / C++ / QML): DMR (BrandMeister, TGIF, Rewind/ODTP), YSF, D-STAR (REF/XRF/DCS), P25, NXDN, M17 and AllStar (IAX) over network reflectors, plus optional USB AMBE vocoders and MMDVM modems.

This repo is the **Android + Windows line** of DroidStar, tracking upstream VU3LVO (`upstream` remote, [rohithzmoi/Droidstar-DMR](https://github.com/rohithzmoi/Droidstar-DMR), branch `Main`). The iOS/macOS project files are kept intact but are not built here. Local branch is `Main`. Check `git log` for local changes before editing.

## Targets

| Target | Kit | Build | Output |
|---|---|---|---|
| Android arm64 | Qt 6.11.3 `android_arm64_v8a` + `gcc_64` host, NDK 27.2.12479018, JDK 17, AGP 9.0 / Gradle 9.3.1, SDK platform = `ANDROID_TARGET_SDK_VERSION` (36), minSdk 31 | `scripts/build-android.sh` (signed) / `UNSIGNED=1 scripts/build-android.sh` | `dist/DroidStar-<ver>-arm64.apk` + `.sha256` |
| Windows x64 | Qt 6.11.3 `mingw_64` + `Tools/mingw1310_64` (MinGW only, not MSVC); compiles on Windows or under Wine, but only runs on real Windows 10 1809+ | `scripts/build-windows.ps1 [-Installer]`; `scripts/stage-windows-dist.sh` refreshes an existing folder | `dist/DroidStar-<ver>-windows-x64/`, `.zip` + `.sha256`, optional `-setup.exe` |
| Linux desktop | Qt 6.11.3 `gcc_64` | used for unit tests only (`tests/`) | `build/tests/` |
| iOS / macOS | Xcode via qmake | not built in this repo | — |

Intermediates go to `build/android`, `build/windows`, `build/tests`. Deliverables go to `dist/` (gitignored). Release signing needs `android/release/signing.properties` + the keystore (gitignored, never commit).

To compile-check Android without packaging or touching `dist/`:

```bash
mkdir -p build/verify-android && cd build/verify-android
ANDROID_SDK_ROOT=/opt/android-sdk ANDROID_NDK_ROOT=/opt/android-sdk/ndk/27.2.12479018 \
  /opt/Qt/6.11.3/android_arm64_v8a/bin/qmake ../../DroidStar.pro -spec android-clang CONFIG+=release
make -j"$(nproc)"
```

## Tests and CI

- `tests/run-tests.sh` builds and runs the Qt Test suite (FEC codecs etc.) with the `gcc_64` kit; `SANITIZE=1` adds ASan/UBSan.
- `scripts/check-versions.sh` verifies every version string agrees with `DroidStar.pro`.
- `.github/workflows/ci.yml` runs on pushes to `Main` and on release tags (`0.45.07d` style; a tag run is never cancelled and must match the version), with both plus an unsigned Android build and a fatal 16 KB page-alignment check of the native libraries.

## Versioning (single source)

Only edit the top of `DroidStar.pro`:

```
DROIDSTAR_UPSTREAM_VERSION = 0.45.07
DROIDSTAR_LETTER = d
```

Everything else is derived: Android versionName/versionCode (`upstream digits * 100 + letter index`, `0.45.07d` → `450704`), `APP_VERSION` on Android and Windows, the Inno installer (`/DMyAppVersion=`), and `dist/` names. `scripts/version.sh` prints it.

Version-bump checklist:
1. Publish the current letter: push `Main`, then `git tag <ver> && git push origin <ver>` (this starts the CI run for the released commit; the tag must equal `scripts/version.sh`), then `gh release create <ver>` with the APK, Windows zip and `.sha256` files. Then bump `DROIDSTAR_LETTER` (or set a new upstream version and `a`).
2. Add the new letter to the "Unreleased" note in both `CHANGELOG-Android.md` and `CHANGELOG-Windows.md` (shared letter; platform-only changes are marked).
3. `scripts/check-versions.sh`, then build both platforms.

## Layout

| Path | Purpose |
|---|---|
| `main.cpp`, `droidstar.*` | App entry and main controller exposed to QML (settings, connect/disconnect, host lists, hoseline scanner) |
| `mode.*` | Base class for a protocol mode; each mode runs on its own thread |
| `dmr.*`, `ysf.*`, `m17.*`, `p25.*`, `nxdn.*`, `ref.*`, `xrf.*`, `dcs.*`, `iax.*` | Network protocol modes (UDP parsing = untrusted input) |
| `DmrDataCodec.*`, `DmrSmsManager.*` | DMR data/SMS |
| `cbptc19696.*`, `cgolay2087.*`, `chamming.*`, `crs129.*`, `Golay24128.*`, `CRCenc.*`, `*Convolution.*`, `YSFFICH.*` | FEC / CRC helpers (MMDVM-derived) |
| `mbe/`, `imbe_vocoder/`, `codec2/` | Software vocoders (AMBE, IMBE, Codec 2) |
| `audioengine.*`, `AudioEnhancer.*` | Audio I/O, RX jitter buffer, AGC, Neural (GTCRN) TX clarity |
| `TranscriptionEngine.*` | On-device speech-to-text (whisper.cpp, sherpa-onnx Parakeet) |
| `QsoReplay*`, `Replay*Writer*` | QSO Replay capture and playback |
| `serialambe.*`, `serialmodem.*`, `androidserialport.*` | USB AMBE vocoder / MMDVM modem (Qt SerialPort on desktop, JNI on Android) |
| `httpmanager.*`, `appupdate.cpp`, `configbackup.cpp`, `vuidupdater.*`, `NetReminderManager.*`, `LogHandler.*`, `pttbuttonmanager.*` | Host-file download, in-app update (Android), settings export/restore, radioid lookup, net reminders, QSO log, hardware PTT |
| `android_platform.cpp`, `desktop_platform.cpp` | Platform glue |
| `ui2026/` | The QML UI (`App2026.qml`, `pages/`, `components/`, `theme/`); `main.qml` only wraps it. All files are listed in `DroidStar.pro` resources |
| `android/` | Manifest, Gradle, Java (`org.dudetronics.droidstar.*`: RadioService, PlatformBridge, Alert/Boot receivers, ConfigTransferActivity; `USBSerialWrapper` + vendored usb-serial-for-android), `res/xml` (backup rules, network security config, FileProvider paths) |
| `windows/` | Windows packaging notes and Inno Setup script |
| `scripts/` | Build, version and packaging scripts |
| `third_party/` | Prebuilt OpenSSL (Android), sherpa-onnx/onnxruntime (all platforms), whisper.cpp source; versions + SHA-256 in `third_party/VERSIONS` |
| `tests/` | Qt Test suite |
| `*.mm`, `*.swift`, `ios/`, `Info.plist*` | iOS/macOS code from upstream (keep intact) |
| `THIRD_PARTY_NOTICES.md` | Licences of bundled/downloaded components (shipped in APK assets and Windows folder) |

## Conventions and gotchas

- Never log passwords, tokens or full auth packets. Release builds drop `qDebug`/`qInfo` (handler in `main.cpp`; `DROIDSTAR_VERBOSE_LOG=1` re-enables), but warnings still reach logcat.
- Saved passwords go through `secretstore.*` (Android Keystore / DPAPI / Keychain), stored as `<KEY>_SEC`; never write new plaintext secrets to QSettings.
- Saved BrandMeister/TGIF passwords are only sent to allow-listed master domains (`isTrustedBrandMeisterMaster` / `isTrustedTgifMaster` in `droidstar.cpp`).
- Every mode drops UDP datagrams that are not from the connected peer (`Mode::is_from_peer`).
- Treat every network and serial byte as untrusted: check lengths before fixed-offset reads.
- `third_party/` binaries are large and in plain git: GitHub refuses LFS uploads to a public fork, so LFS is prepared but off (`.gitattributes`). Don't add more without recording them in `third_party/VERSIONS` and `THIRD_PARTY_NOTICES.md`.
- Android backup excludes `files/settings/`, `replay/`, `models/`, `updates/` (`android/res/xml/data_extraction_rules.xml`); keep it in step with any new on-device data directory.
- Android OpenSSL is built from source by `scripts/build-openssl-android.sh` (OpenSSL 3.5 LTS, `_3` sonames, 16 KB aligned); rerun it for OpenSSL security releases and update `third_party/VERSIONS`.
- `scripts/build-android.sh` wipes `build/android` when the Qt kit or NDK changes (stale Qt jars otherwise win).
- `scripts/stage-windows-dist.sh` refuses to drop an EXE into a dist folder whose Qt DLLs come from another kit.
