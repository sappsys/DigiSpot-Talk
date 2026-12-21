# Changelog

Android and Windows share each version. Changes that apply to one platform only are marked.

Older lettered releases (up to 0.45.07f): [Android](docs/history/DroidStar-Android-0.45.md), [Windows](docs/history/DroidStar-Windows-0.45.md).

## 1.0.1

- **Windows:** USB AMBE sticks and MMDVM modems plugged in while the app is running now appear in the lists, and "Rescan devices" really looks for them. Before, they were only found when the app started.
- **Windows:** AMBE sticks that use a different serial speed, or no hardware flow control, are now supported.
- **Windows:** if an AMBE stick cannot be used, the app tells you why and carries on with the software vocoder.
- The vocoder choice is remembered between restarts. If the stick is unplugged the software vocoder is used, and the stick is selected again when it comes back, even on another port.
- **Windows:** sticks are listed by their own name where they have one, for example "ThumbDV (COM5)" instead of "USB Serial Port".
- Fixed a crash when software TX or RX was switched off without an AMBE stick.

## 1.0.0

The first release with DigiSpot Talk's own version number, and a fresh look.

- New look: navy and sky-blue colours, a new typeface, rounder cards and buttons, and larger small text.
- On phones, a navigation bar at the bottom has Home, Scan, Messages and QSO. Everything else is under More.
- The app now opens on the simple home page unless you have already chosen otherwise. The switch at the top shows the full controls.
- New app icon and splash screen. **Android:** the icon adapts to the launcher's shape and themed icons, and notifications have their own icon.
- About is shorter and introduces the DigiSpot family.
- Versions are now `1.a.b`: `b` goes up for fixes and small changes, `a` for major ones.
- The source code is organised into folders instead of sitting at the top level.

DigiSpot Talk 0.45.07f updates to this version in place and keeps its settings. The older DroidStar builds do not: see [Moving from DroidStar](README.md#moving-from-droidstar).
