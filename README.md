# DigiSpot Talk

DigiSpot Talk is a free, GPL digital voice client for amateur radio, for **Android** and **Windows**: DMR (BrandMeister, TGIF), YSF, M17, P25, NXDN, D-STAR and AllStar. You need an amateur licence. The app talks to the network the way a hotspot would.

It is based on [DroidStar](https://github.com/nostar/DroidStar) by Doug McLain and on VU3LVO's [Droidstar-DMR](https://github.com/rohithzmoi/Droidstar-DMR), upstream version **0.45.07**. The current public release is **0.45.07f** (Android APK and Windows x64 zip), the first one called DigiSpot Talk. Up to 0.45.07e this project was called *DroidStar Android*, and those older releases keep that name. DigiSpot Talk is a separate project, not an official DroidStar release.

## Moving from DroidStar

DigiSpot Talk installs as a **separate app**, and DroidStar will **not** update to it by itself. To move your settings across:

1. In DroidStar, open **About → Settings** and export your settings to a file.
2. Install DigiSpot Talk from the [releases page](https://github.com/sappsys/DigiSpot-Talk/releases).
3. In DigiSpot Talk, open **About → Settings** and restore that file. The app restarts with your settings.
4. Check that it connects, then uninstall DroidStar and delete the exported file.

**The exported file contains your passwords in readable form**, so keep it private.

The file carries your station details, network passwords, custom hosts, and recent and favourite talkgroups. It does not carry net reminders, messages, the QSO log, QSO replays or downloaded speech models. On Windows, some display preferences also go back to their defaults. Copy anything you want to keep before you uninstall DroidStar.

## Credit

- **Doug McLain, AD8DP** wrote the original DroidStar: [nostar/DroidStar](https://github.com/nostar/DroidStar).
- **Rohith Namboothiri, VU3LVO** develops the version this app is built from: [rohithzmoi/Droidstar-DMR](https://github.com/rohithzmoi/Droidstar-DMR), with its [changelog](https://www.vu3lvo.com/droidstar/changelog).
- **VU2TBR (T. Bala)** is credited by VU3LVO for the feedback that shaped much of what is in 0.45.07.

Please report problems with DigiSpot Talk here, not to the DroidStar authors.

## Versions

Android and Windows share one product letter for this line: `0.45.07a`, then `b`, through `z`. Further builds of the same upstream version use the next letter on both platforms together. The Android package code is `450700` plus the letter index (`a` is `450701`) so each letter upgrades in place. The next upstream version, `0.45.08`, can start at `450800`. Shared features added on Android or Windows are brought across to the other before the next letter ships, unless a changelog note marks them as platform-only.

## Building

### Android

`scripts/build-android.sh` builds the arm64 package and signs it with the release keystore in `android/release/`. That is the APK you install locally and the APK published on GitHub. It is written to `dist/DigiSpot-Talk-<version>-arm64.apk`, with a `sha256sum`-format checksum beside it (`.apk.sha256`); publish both. The script expects Qt 6.11.3 for Android (`android_arm64_v8a`) plus the `gcc_64` host kit, NDK 27.2, Android SDK platform 36, and JDK 17. The app targets Android 16 (API 36), runs on Android 12+ (API 31), and its native libraries are 16 KB page aligned for Android 15+ devices. `scripts/package-android-release.sh` runs the same build. `UNSIGNED=1 scripts/build-android.sh` makes an unsigned APK without a keystore (this is what CI does).

The keystore directory is not committed. To build a signed APK you need your own keystore and a matching `signing.properties` in `android/release/` (`storeFile`, `storePassword`, `keyAlias`, `keyPassword` as `key=value` lines). The script reads that file as data, hands the passwords to `androiddeployqt` through the `QT_ANDROID_KEYSTORE_*` environment variables, and checks the result with `apksigner verify --print-certs`. The published GitHub APKs use the project release key, which is not in this repository; keep a private copy of that keystore if you will ship further upgrades of the same package.

The BrandMeister live scanner is HTTPS. Qt for Android does not ship the OpenSSL libraries its TLS plugin loads, so this tree vendors OpenSSL 3.5.10 (LTS) under `third_party/android_openssl/` (Apache-2.0; see that directory's `LICENSE`). It is built from the official source tarball by `scripts/build-openssl-android.sh`. All bundled and downloaded third-party components, with licences, are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md); binary versions and checksums are in [third_party/VERSIONS](third_party/VERSIONS).

Shared radio modes, keyboard PTT, QSO replay (saved as WAV), and Neural AI TX clarity (GTCRN via sherpa-onnx) are in the Android build.

### Windows (desktop)

Windows uses the same shared radio code and `ui2026` UI, plus Qt SerialPort for USB AMBE / MMDVM dongles (the nostar desktop path). Packaging mirrors Android: see [windows/README.md](windows/README.md). It needs the Qt 6.11.3 **MinGW** x64 kit and runs on Windows 10 1809 or later (MSVC kits are not supported, because the project links MinGW import libraries). On Windows, or under Wine:

```
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1 [-Installer]
```

That writes a self-contained folder under `dist/DigiSpot-Talk-<version>-windows-x64/` (`windeployqt`; no Qt install needed on the user’s PC), then builds the `.zip` and its `.sha256` from that folder so both stay in line. `-Installer` also compiles `windows/installer/DigiSpotTalk.iss` with the version passed in.

### Versions, tests and CI

The version lives in one place: `DIGISPOTTALK_UPSTREAM_VERSION` and `DIGISPOTTALK_LETTER` at the top of `DigiSpotTalk.pro`. The Android version name and package code, `APP_VERSION` on both platforms, the installer and the `dist/` file names are all derived from them. `scripts/version.sh` prints the result and `scripts/check-versions.sh` fails if anything disagrees (it also requires both changelogs to mention the current letter). GitHub Actions (`.github/workflows/ci.yml`) runs that check, the Qt Test suite under `tests/`, an unsigned Android build and a 16 KB page-alignment check, on every push to `Main` and on release tags.

Run the tests locally with `tests/run-tests.sh` (Qt 6.11.3 `gcc_64` kit); `SANITIZE=1 tests/run-tests.sh` adds the address and undefined-behaviour sanitizers.

### Releasing

1. Move the "Unreleased" notes in both changelogs under the letter being released, update the public version in this README, and run `scripts/check-versions.sh`.
2. Commit, then build both platforms.
3. Push `Main`, then push the tag: `git tag <version> && git push origin <version>`. The tag must match `scripts/version.sh`; it starts a CI run on the released commit.
4. When CI passes, run `gh release create <version>` with the APK, the Windows zip and their `.sha256` files.
5. Bump `DIGISPOTTALK_LETTER` and add a new "Unreleased" note. Keep that commit local until the next release, so the public `Main` always builds the released version.

What 0.45.07 added upstream — QSO Replay, hardware PTT, Simple mode, the BrandMeister and TGIF password check, and the rest of that release — is described in VU3LVO's [changelog](https://www.vu3lvo.com/droidstar/changelog). Each Android letter is recorded in [CHANGELOG-Android.md](CHANGELOG-Android.md); each Windows letter in [CHANGELOG-Windows.md](CHANGELOG-Windows.md).

## Working on the code

| Path | Purpose |
|---|---|
| `main.cpp`, `digispottalk.*` | App entry and the main controller exposed to QML |
| `mode.*` | Base class for the protocol modes; each mode runs on its own thread |
| `dmr.*`, `ysf.*`, `m17.*`, `p25.*`, `nxdn.*`, `ref.*`, `xrf.*`, `dcs.*`, `iax.*` | Network protocol modes |
| `mbe/`, `imbe_vocoder/`, `codec2/` | Software vocoders |
| `audioengine.*`, `AudioEnhancer.*` | Audio I/O, RX jitter buffer, AGC, Neural TX clarity |
| `TranscriptionEngine.*`, `QsoReplay*` | On-device speech-to-text; QSO capture and playback |
| `serialambe.*`, `serialmodem.*`, `androidserialport.*` | USB AMBE vocoders and MMDVM modems |
| `ui2026/` | The QML UI; new files must be added to the resources in `DigiSpotTalk.pro` |
| `android/`, `windows/`, `scripts/` | Platform packaging and build scripts |
| `third_party/`, `tests/` | Bundled libraries; Qt Test suite |

- Never log passwords, tokens or full login packets. Release builds drop debug and info messages; set `DIGISPOTTALK_VERBOSE_LOG=1` to bring them back.
- Store passwords through `secretstore.*`, never as new plain-text settings. Saved BrandMeister and TGIF passwords only go to the masters allow-listed in `digispottalk.cpp`.
- Treat every network and serial byte as untrusted: check lengths before reading, and drop datagrams that are not from the connected peer (`Mode::is_from_peer`).
- Record new or updated binaries in `third_party/VERSIONS` and `THIRD_PARTY_NOTICES.md`. They are in plain git, because GitHub refuses Git LFS uploads to a public fork.
- If you add an on-device data directory that should stay out of cloud backup, add it to `android/res/xml/data_extraction_rules.xml` and `backup_rules.xml`.

## Taking upstream updates

`upstream` is [rohithzmoi/Droidstar-DMR](https://github.com/rohithzmoi/Droidstar-DMR), branch `Main`. This project has renamed files and classes and removed the iOS code, so a plain merge will conflict. Look at what changed and bring over the parts that matter:

```
git fetch upstream
git log --oneline Main..upstream/Main
git diff <old-upstream> upstream/Main -- '*.cpp' '*.h' ui2026
```

When a new upstream version has been brought over, set `DIGISPOTTALK_UPSTREAM_VERSION` to it and `DIGISPOTTALK_LETTER` back to `a` in `DigiSpotTalk.pro`. Update both changelogs, run `scripts/check-versions.sh`, then rebuild both platforms.

## License

GNU General Public License v3.0. Copyright remains with the original authors. See [LICENSE](LICENSE) and the headers in the source files. Third-party components and their licences: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Logs, settings, favourite talkgroups, net reminders, transcripts, message history, and QSO replays stay on the device. The networks you connect to still see your callsign and DMR ID, the same way they would from a radio.
