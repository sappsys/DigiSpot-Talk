# Third-party notices

DigiSpot Talk is free software under the GNU General Public License v3.0 (see `LICENSE`).
It is a modified version of DroidStar: original work Copyright (C) 2019-2021 Doug McLain AD8DP
(https://github.com/nostar/DroidStar), upstream work Copyright (C) 2024 Rohith Namboothiri VU3LVO
(https://github.com/rohithzmoi/Droidstar-DMR), modifications Copyright (C) 2026 M8NLR.
It includes, links or downloads the components below, each under its own licence.
These notices ship inside the Android APK (`assets/THIRD_PARTY_NOTICES.md`) and in the
Windows package folder. Exact binary versions and SHA-256 checksums are in
[`third_party/VERSIONS`](third_party/VERSIONS).

## Bundled in this repository

| Component | Version | Licence | Where | Full text |
|---|---|---|---|---|
| OpenSSL (Android TLS) | 3.5.10 | Apache-2.0 | `third_party/android_openssl/` | `third_party/android_openssl/LICENSE` |
| sherpa-onnx C API | 2.0.1 (Android, Windows) | Apache-2.0 | `third_party/sherpa-onnx/` | `third_party/sherpa-onnx/LICENSE` |
| ONNX Runtime | 1.28.2 (Android, Windows) | MIT | `third_party/sherpa-onnx/lib/` | `third_party/sherpa-onnx/NOTICE` |
| GTCRN speech-enhancement model (`gtcrn_simple.onnx`) | as shipped by sherpa-onnx | MIT (upstream repository) | `third_party/sherpa-onnx/models/` | `third_party/sherpa-onnx/NOTICE` |
| whisper.cpp / ggml (source) | not recorded | MIT | `third_party/whisper/` | `third_party/whisper/LICENSE` |
| usb-serial-for-android (source) | 3.x line | MIT | `android/src/main/java/com/hoho/` | `android/src/main/java/com/hoho/LICENSE.txt` |
| Codec 2 (source, M17) | — | LGPL-2.1 | `src/vocoders/codec2/` | file headers; https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html |
| mbelib-derived AMBE decoder (source) | — | ISC | `src/vocoders/mbe/` | file headers |
| IMBE vocoder (source, P25; from OP25) | — | GPL-3.0-or-later | `src/vocoders/imbe_vocoder/` | file headers |
| MMDVM FEC / protocol helpers by G4KLX and others (source) | — | GPL-2.0-or-later | `src/fec/`, and parts of `src/modes/` | file headers |
| Font Awesome webfont | 4.7.0 | SIL OFL 1.1 | `assets/fonts/fontawesome-webfont.ttf` | https://openfontlicense.org |
| Outfit typeface (static instances made from the variable font) | — | SIL OFL 1.1 | `assets/fonts/Outfit-*.ttf` | `assets/fonts/Outfit-OFL.txt` |

## Shipped with the binaries but not stored here

| Component | Licence | Notes |
|---|---|---|
| Qt 6 (Core, Gui, Qml, Quick, Quick Controls 2, Network, Multimedia, Concurrent, SerialPort) | LGPL-3.0 | Dynamically linked. Source: https://download.qt.io/ . You may replace the Qt libraries in the Windows folder or the APK with your own build. |
| FFmpeg (Qt Multimedia backend plugin) | LGPL-2.1-or-later | Shipped by Qt's multimedia plugin. |
| MinGW-w64 runtime (Windows) | ZPL-2.1 / public domain + GCC runtime library exception | Statically linked libgcc/libstdc++ (`-static-libgcc -static-libstdc++`). |
| AndroidX Core | Apache-2.0 | Gradle dependency `androidx.core:core`. |

## Downloaded at runtime (on demand, not shipped)

| Model | Source | Licence |
|---|---|---|
| Whisper ggml models | https://huggingface.co/ggerganov/whisper.cpp | MIT |
| NVIDIA Parakeet TDT 0.6B v3 (int8 sherpa-onnx export) | https://huggingface.co/csukuangfj/sherpa-onnx-nemo-parakeet-tdt-0.6b-v3-int8 | CC-BY-4.0 (NVIDIA). Attribution: "Parakeet TDT 0.6B v3 by NVIDIA, used under CC-BY-4.0." |

If you believe a notice is missing or wrong, please open an issue.
