# Android changelog, 0.45.x (archived)

> These are the old lettered releases, up to 0.45.07f. From 1.0.0 onwards, see [CHANGELOG.md](../../CHANGELOG.md).

Android letter releases of DigiSpot Talk, which was called DroidStar up to 0.45.07e. Upstream DroidStar notes stay with VU3LVO: [vu3lvo.com/droidstar/changelog](https://www.vu3lvo.com/droidstar/changelog). Windows letters are in [the Windows list](DroidStar-Windows-0.45.md).

Android and Windows share the same product letter for this line (`0.45.07a`, then `b`, and so on). A letter is assigned only when that build is updated on the public repo. A new upstream version starts again at `a`. Further public builds of the same upstream version use the next letter. The package code is the upstream number times 100, plus the letter index (`a` is 1). Shared features added on either platform are brought across to the other before the next letter ships, unless a note here marks them as platform-only.

## 0.45.07f

Package code 450706. Tracks upstream 0.45.07. Shared letter with Windows.

- The app is now called **DigiSpot Talk**. It has a new Android package, `io.github.sappsys.digispottalk`, so it installs beside DroidStar instead of replacing it, and DroidStar will not offer it as an update. To keep your settings, export them in DroidStar (About → Settings) and restore the file here, then uninstall DroidStar. See the [README](../../README.md#moving-from-droidstar).
- Signed with a new DigiSpot Talk certificate.
- Removed the remaining iPhone, iPad and Mac code, and all donation buttons. The original authors are still credited in About.

## 0.45.07e

Package code 450705. Tracks upstream 0.45.07. Shared letter with Windows.

- Settings → Maintenance is clearer: one "Update all lists" button, plainly named "Update reflector lists" and "Update DMR / NXDN IDs" buttons, a short explanation, and a message when the update finishes or a list could not be downloaded (the previous copy is kept). The buttons are disabled while an update runs.

## 0.45.07d

Package code 450704. Tracks upstream 0.45.07. Shared letter with Windows.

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
- Android: built with Qt 6.11.3 and targets Android 16 (API 36). Native libraries are 16 KB page aligned, so the app runs on Android 15+ devices that use 16 KB memory pages.
- Android: bundled OpenSSL updated to 3.5.10 LTS (3.1 no longer receives security fixes).
- Android: in-app updates are verified against the release's SHA-256 before installing, and the update check no longer accepts invalid certificates.
- Android: background transmit audio now works on Android 12 and 13 (the radio service now declares microphone use).
- Android: passwords, QSO recordings and speech models are excluded from cloud backup and device transfer.
- Android: net reminders are re-armed after a reboot, and the Nets page asks for the "Alarms & reminders" permission when Android has turned it off.
- Android: USB serial permission requests can no longer be spoofed by other apps.

## 0.45.07c

Package code 450703. Tracks upstream 0.45.07. Shared letter with Windows.

- About rechecks GitHub for an APK update every time you open the page (not only the first visit). Visited pages stay loaded for faster switching, which previously left a stale “None”.
- Settings export can create a new file or replace an existing one (with a confirm prompt), closer to the Windows save dialog.
- Android rebuilds invalidate native objects when the version letter changes, so About cannot keep showing the previous letter after a bump.
- RX name lookup from radioid.net now shows city and state after the name (then country), e.g. `Anthony • Covington, Louisiana • US`.
- RX playback uses a PCM jitter buffer before the audio sink (20 ms drain, 600 ms cap), so late network frames are less likely to click or drop out. Depth is set under RX/TX Controls (0–250 ms, default 200) and stored as `AUDIO_RX_JITTER_MS`. Raising or lowering the slider applies live. At end of an over the RX UI stays active until the buffer has played out.

## 0.45.07b

Package code 450702. Tracks upstream 0.45.07. Shared letter with Windows.

- Windows is another product target in this same tree (not a fork). Packaging and Windows-only notes live in [the Windows list](DroidStar-Windows-0.45.md).
- Settings hides Add Bluetooth button when BLE PTT is not supported (Android/Windows). Keyboard-type PTT stays. BLE learn/scan remains iOS-only until a shared Qt Bluetooth path exists.
- Full headset support: TX Noise Reduction, TX HD Voice, and Mic Leveler stay under user control on built-in, USB, wired headset, and Bluetooth mics (shared with Windows; no auto-bypass when an external mic is selected).
- TX clarity toggles no longer snap off on PTT (shared with Windows): capture start must not overwrite the user’s NR / HD Voice / Mic Leveler choices.
- Neural AI TX clarity (GTCRN via sherpa-onnx) is enabled on Android arm64, matching iOS/Windows: `libonnxruntime.so` and `libsherpa-onnx-c-api.so` ship in the APK; the bundled `gtcrn_simple.onnx` model is already in resources. Header layout matches sherpa-onnx v2.0.1 so model warm-up at launch does not fault.

## 0.45.07a

Package code 450701. Tracks upstream 0.45.07. First public Android build from that tree.

- Arm64 package for Android 12 and newer.
- BrandMeister live scan can connect. The build includes the OpenSSL 3 libraries Qt’s Android TLS plugin loads.
- iOS-only pieces stay on iOS: Live Activity, Bluetooth PTT, and Apple Speech. Keyboard PTT and QSO replay (WAV) are in the Android build. (Neural AI / sherpa GTCRN arrived in 0.45.07b.)
- Filtering the Scan list, then opening Settings, no longer freezes the display. Scan stops updating before the menu closes, Settings opens on the next frame, and the live card grid no longer feeds a layout loop.
- About identifies this as an Android build made by M8NLR.
- Doug McLain remains original copyright. Rohith Namboothiri VU3LVO is listed as upstream copyright. Modification copyright is M8NLR, 2026.
- Buy Me a Coffee, PayPal, and the official-website button are hidden on Android. The GitHub link opens [sappsys/DroidStar-Android](https://github.com/sappsys/DroidStar-Android).
- The splash line says 73 de M8NLR. The drawer and the home footer do not show a Made with VU3LVO line.
- New launcher icon for this Android line.
- The About page, splash, and drawer use a DroidStar wordmark that reads “Android by M8NLR”.
- The important notice says this Android version is made by M8NLR and is available for public release.
- About has an Update button. It shows the installed version and the newer public release when one exists. Available update says Checking, then the version, None, or Check Failed.
- About can export a copy of the settings and, only when Restore is pressed, merge that file into the settings already in the app. Keys this version already has, and the file does not, stay. The file includes the hotspot passwords.
- Local builds use the same release keystore as the APK published on GitHub. The package name is `DroidStar-<version>-arm64.apk`.
