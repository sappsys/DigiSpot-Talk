# Windows changelog, 0.45.x (archived)

> These are the old lettered releases, up to 0.45.07f. From 1.0.0 onwards, see [CHANGELOG.md](../../CHANGELOG.md).

Windows letter releases of DigiSpot Talk, which was called DroidStar up to 0.45.07e. Upstream DroidStar notes stay with VU3LVO: [vu3lvo.com/droidstar/changelog](https://www.vu3lvo.com/droidstar/changelog). Android letters are in [the Android list](DroidStar-Android-0.45.md).

Android and Windows share the same product letter for this line (`0.45.07a`, then `b`, and so on). A letter is assigned only when that build is updated on the public repo. A new upstream version starts again at `a`. Shared features added on either platform are brought across to the other before the next letter ships, unless a note here marks them as platform-only (for example Android APK updates, or Windows USB serial dongles).

## 0.45.07f

Package name `DigiSpot-Talk-0.45.07f-windows-x64` (folder or zip). Shared letter with Android. Requires Windows 10 1809 or later.

- The app is now called **DigiSpot Talk** (`DigiSpotTalk.exe`). It keeps its own settings and does not replace DroidStar. To keep your settings, export them in DroidStar (About → Settings) and restore the file here, then remove DroidStar. See the [README](../../README.md#moving-from-droidstar).
- Removed the remaining iPhone, iPad and Mac code, and all donation buttons. The original authors are still credited in About.

## 0.45.07e

Package name `DroidStar-0.45.07e-windows-x64` (folder or zip). Shared letter with Android. Requires Windows 10 1809 or later.

- Settings → Maintenance is clearer: one "Update all lists" button, plainly named "Update reflector lists" and "Update DMR / NXDN IDs" buttons, a short explanation, and a message when the update finishes or a list could not be downloaded (the previous copy is kept). The buttons are disabled while an update runs.

## 0.45.07d

Package name `DroidStar-0.45.07d-windows-x64` (folder or zip). Shared letter with Android. Requires Windows 10 1809 or later.

- Scan search: a leading `^` matches talkgroup IDs by prefix only (e.g. `^235` finds TGs that start with 235), not names or callsigns. Favourites search now also matches talker alias, like the Live tab.
- Security: saved BrandMeister / TGIF / AllStar passwords are now stored encrypted by the operating system and are never written to the debug log. Your saved BrandMeister / TGIF password is only sent to official BrandMeister and TGIF masters; other hosts use the password from their own host entry.
- Security: every mode now ignores network packets that don't come from the server you connected to. DMR can no longer be switched to Rewind or redirected by a stray packet.
- AllStar (IAX): nodes that only offer plain-text passwords are refused (MD5 login is unchanged).
- Connecting: YSF, D-STAR, P25, NXDN and M17 now retry the connection, report DNS failures and "Connection timed out" instead of hanging on Connecting, and notice when a reflector stops answering.
- DMR: a single lost packet during login no longer shows as a wrong password; the login is retried.
- RX audio: when a second station keys up right after the first, the start of their over is no longer clipped, and QSO Replay / captions split at the right place.
- QSO Replay: seeking now works.
- Speech-to-text models are downloaded from fixed versions and checked against SHA-256 before use.
- Fixes for crashes and memory leaks with USB AMBE vocoders and MMDVM modems, M17 with long callsigns, and on exit. Fixed a check that stopped DV Dongle (AMBE2020) audio from ever being decoded. M17 error correction is improved at the start of each frame.
- Settings restore only imports known settings and shows how many entries it skipped; exports warn that they contain passwords. A corrupt QSO log or nets file is set aside instead of being wiped.
- Scan: re-selecting Scan no longer freezes the live list, and a tap always tunes the talkgroup you pressed. A notice shows when results are capped at 40.
- Accessibility: Scan and Home buttons now have screen-reader labels and larger touch targets.
- Changing the audio input or output device now takes effect without reconnecting.
- Windows: built with Qt 6.11.3 and MinGW 13.1; requires Windows 10 1809 or later.
- Windows: the folder, zip and installer include third-party licence notices and ship with `.sha256` checksums.

## 0.45.07c

Package name `DroidStar-0.45.07c-windows-x64` (folder or zip). Shared letter with Android.

- RX name lookup from radioid.net now shows city and state after the name (then country), e.g. `Anthony • Covington, Louisiana • US`.
- RX playback uses a PCM jitter buffer before the audio sink (20 ms drain, 600 ms cap), so late network frames are less likely to click or drop out on Windows. Depth is set under RX/TX Controls (0–250 ms, default 200) and stored as `AUDIO_RX_JITTER_MS`. Raising or lowering the slider applies live. At end of an over the RX UI stays active until the buffer has played out.

## 0.45.07b

First public Windows build from this tree. Shared letter with Android. Package name `DroidStar-0.45.07b-windows-x64` (folder or zip).

- First Windows packaging in this tree: `windows/`, `scripts/build-windows.ps1`, self-contained x64 folder via `windeployqt`, optional Inno Setup. Same shared radio code and `ui2026` UI as Android, plus Qt SerialPort for USB AMBE / MMDVM dongles.
- About identifies this as a Windows build made by M8NLR. Splash, drawer, About wordmark, window icon, and EXE icon use the same M8NLR imagery as the Android line.
- Doug McLain remains original copyright. Rohith Namboothiri VU3LVO is listed as upstream copyright. Modification copyright is M8NLR, 2026.
- Buy Me a Coffee, PayPal, and the official-website button are hidden on Windows. The GitHub link opens [sappsys/DroidStar-Android](https://github.com/sappsys/DroidStar-Android).
- The splash line says 73 de M8NLR. The drawer and the home footer do not show a Made with VU3LVO line.
- The important notice says this Windows version is made by M8NLR and is available for public release.
- About can export a copy of the settings and, only when Restore is pressed, merge that file into the settings already in the app (native file dialogs). Keys this version already has, and the file does not, stay. The file includes the hotspot passwords. After restore the app restarts.
- Package name is `DroidStar-<version>-windows-x64` (folder or zip). Users do not need Qt installed.
- Not in Windows: Android in-app APK Update. iOS-only pieces stay on iOS (including Bluetooth LE PTT learn/scan). Settings no longer shows a dead Add Bluetooth button; keyboard-type PTT remains.
- Platform-only for now: Bluetooth LE hardware PTT (iOS CoreBluetooth). A Windows/Android BLE path would be new work, not a stub.
- Full headset support: TX Noise Reduction, TX HD Voice, and Mic Leveler follow the user settings on built-in, USB, wired headset, and Bluetooth mics (no more auto-bypass when an external mic is selected). Clarity-card taps use `preventStealing` so the main scroll view does not eat clicks.
- Settings toggle tiles (including TX HD Voice Clarity) no longer fight the Switch control: the row press handler stops short of the switch and ignores no-op toggles, so desktop clicks cannot double-fire and snap the switch back.
- TX HD Voice / NR / Mic Leveler no longer snap off when you key up: PTT starts capture, which used to re-detect the mic and push a full settings sync that overwrote those toggles. Mic tracking no longer emits that sync, and the UI keeps the user’s TX clarity choices.
- Neural AI TX clarity (GTCRN via sherpa-onnx) is enabled on Windows, matching iOS/Android: the package includes `sherpa-onnx-c-api.dll`, `onnxruntime.dll`, and the bundled `gtcrn_simple.onnx` model already in resources. TX HD Voice / Neural path uses the same OnlineSpeechDenoiser code as iOS.
- Startup crash with Neural AI fixed: the sherpa-onnx C API header matches the v2.0.1 DLL layout (`dpdfnet` attenuation + `voxlock` fields).
