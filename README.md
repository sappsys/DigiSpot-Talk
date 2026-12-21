![DigiSpot Talk](docs/images/banner.png)

# DigiSpot Talk

**Talk on the amateur digital voice networks from your phone or PC, with no radio or hotspot needed.** DigiSpot Talk is a free, open-source client for **Android** and **Windows**. It supports DMR (BrandMeister, TGIF), D-STAR, YSF, P25, NXDN, M17 and AllStar. You need an amateur radio licence to use it.

### [Download the latest release](https://github.com/sappsys/DigiSpot-Talk/releases/latest)

| | |
|---|---|
| **Android 12 or later** (arm64) | Download the `.apk` and open it on your phone |
| **Windows 10 1809 or later** (x64) | Download the `.zip`, unzip it and run `DigiSpotTalk.exe` |

![DigiSpot Talk on a phone: home, scan, settings and about](docs/images/phone.png)

![DigiSpot Talk on a PC](docs/images/desktop.png)

## What it does

- **Simple or full controls.** The simple home page has a mode, a server, a talkgroup and a talk button. One switch at the top shows everything else.
- **Live scan.** See which BrandMeister talkgroups are active and jump to one, or follow your favourites.
- **DMR messages, QSO log and net reminders.**
- **QSO Replay** records recent overs so you can hear them again.
- **On-device extras:** live transcription and neural transmit noise reduction, with no cloud service.
- **Hardware support:** push-to-talk buttons, USB AMBE vocoders and MMDVM modems.

## Part of the DigiSpot family

DigiSpot Talk is the companion to **[DigiSpot](https://github.com/sappsys/DigiSpot-Release)**, a multi-mode digital voice hotspot and gateway for the Raspberry Pi.

DigiSpot turns a Pi and an MMDVM-type modem board into a complete hotspot that you set up from a web page, with no Linux knowledge needed. It covers DMR, D-STAR, YSF, P25, NXDN, M17 and EchoLink, can link between modes, and has a live web dashboard and updates that roll back if something goes wrong. It is free to use.

| | Use it when |
|---|---|
| **DigiSpot** ([download](https://github.com/sappsys/DigiSpot-Release), [website](https://www.digispot.uk/)) | You have a digital radio and want your own hotspot |
| **DigiSpot Talk** (this project) | You want to talk from a phone or PC |

They work independently: you do not need one to use the other. DigiSpot itself is closed-source freeware; DigiSpot Talk is open source under the GPL.

## Moving from DroidStar

DigiSpot Talk installs as a **separate app**, and the older *DroidStar Android* builds from this project will **not** update to it by itself. To move your settings across:

1. In DroidStar, open **About → Settings** and export your settings to a file.
2. Install DigiSpot Talk from the [releases page](https://github.com/sappsys/DigiSpot-Talk/releases).
3. In DigiSpot Talk, open **About → Settings** and restore that file. The app restarts with your settings.
4. Check that it connects, then uninstall DroidStar and delete the exported file.

**The exported file contains your passwords in readable form**, so keep it private.

The file carries your station details, network passwords, custom hosts, and recent and favourite talkgroups. It does not carry net reminders, messages, the QSO log, QSO replays or downloaded speech models. On Windows, some display preferences also go back to their defaults. Copy anything you want to keep before you uninstall DroidStar.

## Credit

- **Doug McLain, AD8DP** wrote the original DroidStar: [nostar/DroidStar](https://github.com/nostar/DroidStar).
- **Rohith Namboothiri, VU3LVO** develops the version this app was built from (0.45.07): [rohithzmoi/Droidstar-DMR](https://github.com/rohithzmoi/Droidstar-DMR), with its [changelog](https://www.vu3lvo.com/droidstar/changelog).
- **VU2TBR (T. Bala)** is credited by VU3LVO for the feedback that shaped much of what is in 0.45.07.

Please report problems with DigiSpot Talk here, not to the DroidStar authors.

DigiSpot Talk is a separate project, not an official DroidStar release.

## Building

### Android

`scripts/build-android.sh` builds the arm64 package and signs it with the release keystore in `android/release/`. That is the APK you install locally and the APK published on GitHub. It is written to `dist/DigiSpot-Talk-<version>-arm64.apk`, with a `sha256sum`-format checksum beside it (`.apk.sha256`); publish both. The script expects Qt 6.11.3 for Android (`android_arm64_v8a`) plus the `gcc_64` host kit, NDK 27.2, Android SDK platform 36, and JDK 17. The app targets Android 16 (API 36), runs on Android 12+ (API 31), and its native libraries are 16 KB page aligned for Android 15+ devices. `scripts/package-android-release.sh` runs the same build. `UNSIGNED=1 scripts/build-android.sh` makes an unsigned APK without a keystore (this is what CI does).

The keystore directory is not committed. To build a signed APK you need your own keystore and a matching `signing.properties` in `android/release/` (`storeFile`, `storePassword`, `keyAlias`, `keyPassword` as `key=value` lines). The script reads that file as data, hands the passwords to `androiddeployqt` through the `QT_ANDROID_KEYSTORE_*` environment variables, and checks the result with `apksigner verify --print-certs`. The published GitHub APKs use the project release key, which is not in this repository; keep a private copy of that keystore if you will ship further upgrades of the same package.

The BrandMeister live scanner is HTTPS. Qt for Android does not ship the OpenSSL libraries its TLS plugin loads, so this tree vendors OpenSSL 3.5.10 (LTS) under `third_party/android_openssl/` (Apache-2.0; see that directory's `LICENSE`). It is built from the official source tarball by `scripts/build-openssl-android.sh`. All bundled and downloaded third-party components, with licences, are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md); binary versions and checksums are in [third_party/VERSIONS](third_party/VERSIONS).

Shared radio modes, keyboard PTT, QSO replay (saved as WAV), and Neural AI TX clarity (GTCRN via sherpa-onnx) are in the Android build.

### Windows (desktop)

Windows uses the same shared radio code and interface, plus Qt SerialPort for USB AMBE / MMDVM dongles (the original DroidStar desktop path). Packaging mirrors Android: see [windows/README.md](windows/README.md). It needs the Qt 6.11.3 **MinGW** x64 kit and runs on Windows 10 1809 or later (MSVC kits are not supported, because the project links MinGW import libraries). On Windows, or under Wine:

```
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1 [-Installer]
```

That writes a self-contained folder under `dist/DigiSpot-Talk-<version>-windows-x64/` (`windeployqt`; no Qt install needed on the user’s PC), then builds the `.zip` and its `.sha256` from that folder so both stay in line. `-Installer` also compiles `windows/installer/DigiSpotTalk.iss` with the version passed in.

### Versions

Versions are `1.a.b`, and Android and Windows always share the same one:

- **`b`, the patch**, goes up for fixes and small improvements. This is the usual step.
- **`a`, the sub-release**, goes up for major changes, and `b` goes back to 0.

The version is set in one place: `DIGISPOTTALK_VERSION` at the top of `DigiSpotTalk.pro`. The Android package code (`1.2.13` becomes `1002013`), the version shown in the app, the installer and the `dist/` file names all come from it. `scripts/version.sh` prints it, and `scripts/check-versions.sh` fails if anything disagrees or if [CHANGELOG.md](CHANGELOG.md) has no entry for it.

Releases before 1.0.0 used lettered versions that followed DroidStar (`0.45.07a` to `0.45.07f`). Their notes are in [docs/history](docs/history).

### Tests and CI

`tests/run-tests.sh` runs the unit tests (Qt 6.11.3 `gcc_64` kit); `SANITIZE=1 tests/run-tests.sh` adds the address and undefined-behaviour sanitizers. GitHub Actions runs the version check, the tests, an unsigned Android build and a 16 KB page-alignment check on every push to `Main` and on release tags.

### Releasing

1. Set `DIGISPOTTALK_VERSION`, add the version to `CHANGELOG.md`, and run `scripts/check-versions.sh`.
2. Commit, then build both platforms.
3. Push `Main`, then the tag: `git tag v<version> && git push origin v<version>`. The tag must match `scripts/version.sh --tag`.
4. When CI passes, run `gh release create v<version>` with the APK, the Windows zip and their `.sha256` files. Keep the file names the scripts give them: the in-app updates on both platforms look for those.

Keep a version bump local until the release it belongs to, so the public `Main` always builds the released version.

## Working on the code

| Path | Purpose |
|---|---|
| `src/app/` | Start-up, the main controller exposed to QML, settings, downloads, updates, messages, log |
| `src/modes/` | The network protocols: DMR, YSF, D-STAR, P25, NXDN, M17, AllStar. Each runs on its own thread |
| `src/fec/` | Error correction and checksums |
| `src/audio/` | Audio input and output, transmit clean-up, transcription, QSO Replay |
| `src/vocoders/` | Software vocoders: AMBE, IMBE, Codec 2 |
| `src/hardware/` | USB AMBE vocoders, MMDVM modems, push-to-talk buttons |
| `src/platform/` | Android and desktop specifics |
| `qml/` | The interface: `pages/`, `components/`, and colours and sizes in `theme/Tokens.qml` |
| `assets/` | Fonts and images built into the app |
| `android/`, `windows/` | Packaging for each platform |
| `scripts/`, `tests/` | Build and version scripts; unit tests |
| `third_party/` | Bundled libraries |
| `docs/` | README images and the old changelogs |

- List new QML files and assets in the resources in `DigiSpotTalk.pro`. Don't give a resource folder a two-letter name: qmake drops the path.
- Never log passwords, tokens or full login packets. Release builds drop debug and info messages; set `DIGISPOTTALK_VERBOSE_LOG=1` to bring them back.
- Store passwords through `secretstore.*`, never as new plain-text settings. Saved BrandMeister and TGIF passwords only go to the masters allow-listed in `src/app/digispottalk.cpp`.
- Treat every network and serial byte as untrusted: check lengths before reading, and drop datagrams that are not from the connected peer (`Mode::is_from_peer`).
- Record new or updated binaries in `third_party/VERSIONS` and `THIRD_PARTY_NOTICES.md`. They are in plain git, because GitHub refuses Git LFS uploads to a public fork.
- If you add an on-device data directory that should stay out of cloud backup, add it to `android/res/xml/data_extraction_rules.xml` and `backup_rules.xml`.

## Taking upstream updates

DigiSpot Talk has its own version numbers, but fixes can still be brought over from [rohithzmoi/Droidstar-DMR](https://github.com/rohithzmoi/Droidstar-DMR) (branch `Main`). Files have moved, so a plain merge will conflict. Look at what changed and port the parts that matter:

```
git remote add upstream https://github.com/rohithzmoi/Droidstar-DMR.git   # once
git fetch upstream
git diff <last-ported-commit> upstream/Main -- '*.cpp' '*.h' ui2026
```

The last upstream version brought over is **0.45.07**. Its `ui2026/` folder is `qml/` here, and its top-level sources are under `src/`.

## License

GNU General Public License v3.0. Copyright remains with the original authors. See [LICENSE](LICENSE) and the headers in the source files. Third-party components and their licences: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Logs, settings, favourite talkgroups, net reminders, transcripts, message history, and QSO replays stay on the device. The networks you connect to still see your callsign and DMR ID, the same way they would from a radio.
