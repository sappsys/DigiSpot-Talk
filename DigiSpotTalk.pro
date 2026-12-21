QT += quick quickcontrols2 network multimedia core gui concurrent

unix:!android:QT += serialport
win32:QT += serialport
# Desktop settings export/restore uses QFileDialog.
!android:QT += widgets
!win32:LIBS += -ldl
win32:LIBS += -lws2_32 -lz
# Dynamic Qt + windeployqt for a self-contained folder. MinGW may still
# prefer a static runtime; do not force a fully static Qt link.
win32-g++:QMAKE_LFLAGS += -static-libgcc -static-libstdc++
QMAKE_LFLAGS_WINDOWS += --enable-stdcall-fixup
# ---------------------------------------------------------------------------
# Version: the ONLY place to bump. Everything else (Android versionName/Code,
# APP_VERSION on Android and Windows, the Inno Setup installer, dist/ file names)
# is derived from this line. scripts/check-versions.sh verifies that.
#   1.<sub-release>.<patch>   patch: fixes and small changes; sub-release: major changes
# Package code = major * 1000000 + sub-release * 1000 + patch: 1.0.0 -> 1000000, 1.2.13 -> 1002013.
# (DroidStar-era builds ended at 450706, so every 1.x build installs over them.)
# ---------------------------------------------------------------------------
DIGISPOTTALK_VERSION = 1.0.2

DS_VERSION_PARTS = $$split(DIGISPOTTALK_VERSION, .)
count(DS_VERSION_PARTS, 3, !=): error("DIGISPOTTALK_VERSION must look like 1.0.0")
DS_MAJOR = $$member(DS_VERSION_PARTS, 0)
DS_MINOR = $$member(DS_VERSION_PARTS, 1)
DS_PATCH = $$member(DS_VERSION_PARTS, 2)
greaterThan(DS_MINOR, 999)|greaterThan(DS_PATCH, 999): error("DIGISPOTTALK_VERSION parts must stay below 1000")
# Zero-padded text, so no arithmetic: <major><3 digits><3 digits>
lessThan(DS_MINOR, 10): DS_MINOR = 00$$DS_MINOR
else: lessThan(DS_MINOR, 100): DS_MINOR = 0$$DS_MINOR
lessThan(DS_PATCH, 10): DS_PATCH = 00$$DS_PATCH
else: lessThan(DS_PATCH, 100): DS_PATCH = 0$$DS_PATCH
DIGISPOTTALK_VERSION_CODE = $${DS_MAJOR}$${DS_MINOR}$${DS_PATCH}

VERSION = $$DIGISPOTTALK_VERSION
win32:RC_ICONS = assets/images/digispottalk.ico
win32:QMAKE_TARGET_PRODUCT = DigiSpot Talk
win32:QMAKE_TARGET_DESCRIPTION = DigiSpot Talk
win32:QMAKE_TARGET_COMPANY = M8NLR
# Same version as Android. Packaging lives in windows/.
DEFINES += APP_VERSION=\\\"$${DIGISPOTTALK_VERSION}\\\"
win32:DEFINES += DIGISPOTTALK_WINDOWS=1
# Neural TX clarity (GTCRN via sherpa-onnx). Windows ships DLLs next to the EXE;
# Android loads the arm64 .so files through ANDROID_EXTRA_LIBS.
win32:LIBS += -L$$PWD/third_party/sherpa-onnx/lib/win-x64 -lsherpa-onnx-c-api -lonnxruntime
android:LIBS += -L$$PWD/third_party/sherpa-onnx/lib/android-arm64-v8a -lsherpa-onnx-c-api -lonnxruntime
VERSION_BUILD='$(shell cd $$PWD;git rev-parse --short HEAD)'
DEFINES += VERSION_NUMBER=\"\\\"$${VERSION_BUILD}\\\"\"
DEFINES += QT_DEPRECATED_WARNINGS
#DEFINES += QT_DEBUG_PLUGINS=1
#DEFINES += VOCODER_PLUGIN
#DEFINES += USE_FLITE
#DEFINES += USE_EXTERNAL_CODEC2
#DEFINES += USE_MD380_VOCODER

# Headers are included by bare name; only the vocoders and third_party use a folder prefix.
INCLUDEPATH += $$PWD src/app src/modes src/fec src/audio src/hardware src/platform src/vocoders

SOURCES += \
        src/fec/CRCenc.cpp \
        src/app/vuidupdater.cpp \
        src/app/LogHandler.cpp \
       src/fec/Golay24128.cpp \
        src/fec/M17Convolution.cpp \
        src/fec/SHA256.cpp \
        src/fec/YSFConvolution.cpp \
        src/fec/YSFFICH.cpp \
        src/audio/AudioEnhancer.cpp \
        src/audio/audioengine.cpp \
        src/fec/cbptc19696.cpp \
        src/fec/cgolay2087.cpp \
        src/fec/chamming.cpp \
        src/fec/crs129.cpp \
        src/modes/dcs.cpp \
        src/modes/DmrDataCodec.cpp \
        src/app/DmrSmsManager.cpp \
        src/modes/dmr.cpp \
        src/app/digispottalk.cpp \
        src/hardware/pttbuttonmanager.cpp \
        src/hardware/pttclassifier.cpp \
        src/app/httpmanager.cpp \
        src/modes/iax.cpp \
        src/vocoders/imbe_vocoder/aux_sub.cc \
        src/vocoders/imbe_vocoder/basicop2.cc \
        src/vocoders/imbe_vocoder/ch_decode.cc \
        src/vocoders/imbe_vocoder/ch_encode.cc \
        src/vocoders/imbe_vocoder/dc_rmv.cc \
        src/vocoders/imbe_vocoder/decode.cc \
        src/vocoders/imbe_vocoder/dsp_sub.cc \
        src/vocoders/imbe_vocoder/encode.cc \
        src/vocoders/imbe_vocoder/imbe_vocoder.cc \
        src/vocoders/imbe_vocoder/imbe_vocoder_impl.cc \
        src/vocoders/imbe_vocoder/math_sub.cc \
        src/vocoders/imbe_vocoder/pe_lpf.cc \
        src/vocoders/imbe_vocoder/pitch_est.cc \
        src/vocoders/imbe_vocoder/pitch_ref.cc \
        src/vocoders/imbe_vocoder/qnt_sub.cc \
        src/vocoders/imbe_vocoder/rand_gen.cc \
        src/vocoders/imbe_vocoder/sa_decode.cc \
        src/vocoders/imbe_vocoder/sa_encode.cc \
        src/vocoders/imbe_vocoder/sa_enh.cc \
        src/vocoders/imbe_vocoder/tbls.cc \
        src/vocoders/imbe_vocoder/uv_synt.cc \
        src/vocoders/imbe_vocoder/v_synt.cc \
        src/vocoders/imbe_vocoder/v_uv_det.cc \
        src/modes/m17.cpp \
        src/app/main.cpp \
        src/modes/mode.cpp \
        src/modes/nxdn.cpp \
        src/modes/p25.cpp \
        src/modes/ref.cpp \
        src/modes/xrf.cpp \
        src/modes/ysf.cpp \
        src/audio/QsoReplayEngine.cpp \
        src/audio/QsoReplayPlayer.cpp \
        src/audio/ReplayWavWriter.cpp \
        src/audio/TranscriptionEngine.cpp \
        src/app/NetReminderManager.cpp \
        src/app/appupdate.cpp \
        src/app/configbackup.cpp \
        third_party/whisper/whisper.cpp \
        third_party/whisper/ggml.c \
        third_party/whisper/ggml-alloc.c \
        third_party/whisper/ggml-backend.c \
        third_party/whisper/ggml-quants.c
# Android-specific source files
android:QT += core-private
android:SOURCES += src/hardware/androidserialport.cpp src/platform/android_platform.cpp

# Platform notification hooks for desktop (Windows / Linux)
!android:SOURCES += src/platform/desktop_platform.cpp
# Saved-password protection (src/app/secretstore.h): Android Keystore via SecretStore.java, Windows DPAPI,
# plaintext fallback elsewhere.
HEADERS += src/app/secretstore.h src/app/settingsimport.h src/app/updateswap.h
win32:LIBS += -lcrypt32

SOURCES += src/hardware/serialambe.cpp src/hardware/serialmodem.cpp src/app/secretstore.cpp


# Folder names here need three or more letters: qmake drops the path of two-letter ones ("ui/").
resources.files = qml/Main.qml \
                  qml/AppWindow.qml \
                  assets/fonts/fontawesome-webfont.ttf \
                  assets/fonts/Outfit-Regular.ttf \
                  assets/fonts/Outfit-Medium.ttf \
                  assets/fonts/Outfit-SemiBold.ttf \
                  assets/fonts/Outfit-Bold.ttf \
                  qml/components/BottomNav.qml \
                  qml/components/UpdateDialog.qml \
                  assets/images/digispottalk.png \
                  qml/theme/Tokens.qml \
                  qml/components/AppCard.qml \
                  qml/components/DrawerItem.qml \
                  qml/components/CollapsibleSection.qml \
                  qml/components/SearchableComboSheet.qml \
                  qml/components/AppTextField.qml \
                  qml/components/FormField.qml \
                  qml/components/ToggleRow.qml \
                  qml/components/ToggleInfoCard.qml \
                  qml/components/ChipToggle.qml \
                  qml/components/SegmentedControl.qml \
                  qml/components/AppButton.qml \
                  qml/components/HeaderAction.qml \
                  qml/components/Toast.qml \
                  qml/components/TxButton.qml \
                  qml/components/AppDialog.qml \
                  qml/components/ChatAvatar.qml \
                  qml/components/ChatPill.qml \
                  qml/components/RoundIconButton.qml \
                  qml/components/ReplayPlayerBar.qml \
                  qml/components/PttButtonAddSheet.qml \
                  qml/components/AuthCheckSheet.qml \
                  qml/components/RecentTgSheet.qml \
                  qml/components/TxEdgeGlow.qml \
                  qml/pages/MainPage.qml \
                  qml/pages/SimplePage.qml \
                  qml/pages/ScanPage.qml \
                  qml/pages/MessagesPage.qml \
                  qml/pages/SettingsPage.qml \
                  qml/pages/QsoPage.qml \
                  qml/pages/NetsPage.qml \
                  qml/pages/LogPage.qml \
                  qml/pages/HostsPage.qml \
                  qml/pages/AboutPage.qml \
                  third_party/sherpa-onnx/models/gtcrn_simple.onnx
resources.prefix = /$${TARGET}
RESOURCES += resources

# Additional import path used to resolve QML modules in Qt Creator's code model
QML_IMPORT_PATH =

# Additional import path used to resolve QML modules just for Qt Quick Designer
QML_DESIGNER_IMPORT_PATH =

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

HEADERS += \
	src/fec/CRCenc.h \
	src/modes/DMRDefines.h \
	src/app/vuidupdater.h \
	src/app/LogHandler.h \
	src/hardware/pttbuttonmanager.h \
	src/hardware/pttclassifier.h \
     src/fec/Golay24128.h \
	src/fec/M17Convolution.h \
	src/modes/M17Defines.h \
	src/modes/MMDVMDefines.h \
	src/fec/SHA256.h \
	src/fec/YSFConvolution.h \
	src/fec/YSFFICH.h \
	src/audio/AudioEnhancer.h \
	src/audio/audioengine.h \
	src/fec/cbptc19696.h \
	src/fec/cgolay2087.h \
	src/fec/chamming.h \
	src/fec/crs129.h \
	src/modes/dcs.h \
	src/modes/DmrDataCodec.h \
	src/app/DmrSmsManager.h \
	src/modes/dmr.h \
	src/app/digispottalk.h \
	src/app/httpmanager.h \
	src/modes/iax.h \
	src/modes/iaxdefines.h \
	src/vocoders/imbe_vocoder/aux_sub.h \
	src/vocoders/imbe_vocoder/basic_op.h \
	src/vocoders/imbe_vocoder/ch_decode.h \
	src/vocoders/imbe_vocoder/ch_encode.h \
	src/vocoders/imbe_vocoder/dc_rmv.h \
	src/vocoders/imbe_vocoder/decode.h \
	src/vocoders/imbe_vocoder/dsp_sub.h \
	src/vocoders/imbe_vocoder/encode.h \
	src/vocoders/imbe_vocoder/globals.h \
	src/vocoders/imbe_vocoder/imbe.h \
	src/vocoders/imbe_vocoder/imbe_vocoder.h \
	src/vocoders/imbe_vocoder/imbe_vocoder_api.h \
	src/vocoders/imbe_vocoder/imbe_vocoder_impl.h \
	src/vocoders/imbe_vocoder/math_sub.h \
	src/vocoders/imbe_vocoder/pe_lpf.h \
	src/vocoders/imbe_vocoder/pitch_est.h \
	src/vocoders/imbe_vocoder/pitch_ref.h \
	src/vocoders/imbe_vocoder/qnt_sub.h \
	src/vocoders/imbe_vocoder/rand_gen.h \
	src/vocoders/imbe_vocoder/sa_decode.h \
	src/vocoders/imbe_vocoder/sa_encode.h \
	src/vocoders/imbe_vocoder/sa_enh.h \
	src/vocoders/imbe_vocoder/tbls.h \
	src/vocoders/imbe_vocoder/typedef.h \
	src/vocoders/imbe_vocoder/typedefs.h \
	src/vocoders/imbe_vocoder/uv_synt.h \
	src/vocoders/imbe_vocoder/v_synt.h \
	src/vocoders/imbe_vocoder/v_uv_det.h \
	src/modes/m17.h \
	src/modes/mode.h \
	src/modes/nxdn.h \
	src/modes/p25.h \
	src/modes/ref.h \
	src/vocoders/vocoder_plugin.h \
	src/modes/xrf.h \
	src/modes/ysf.h \
        src/audio/QsoReplayCapture.h \
        src/audio/QsoReplayEngine.h \
        src/audio/QsoReplayPlayer.h \
        src/audio/ReplayFileWriter.h \
        src/audio/TranscriptionEngine.h \
        src/app/NetReminderManager.h \
        src/platform/platform_notifications.h \
        third_party/whisper/whisper.h \
        third_party/whisper/ggml.h \
        third_party/whisper/ggml-alloc.h \
        third_party/whisper/ggml-backend.h \
        third_party/whisper/ggml-backend-impl.h \
        third_party/whisper/ggml-impl.h \
        third_party/whisper/ggml-quants.h

!contains(DEFINES, USE_EXTERNAL_CODEC2){
HEADERS += \
	src/vocoders/codec2/codec2_api.h \
	src/vocoders/codec2/codec2_internal.h \
	src/vocoders/codec2/defines.h \
	src/vocoders/codec2/kiss_fft.h \
	src/vocoders/codec2/lpc.h \
	src/vocoders/codec2/nlp.h \
	src/vocoders/codec2/qbase.h \
	src/vocoders/codec2/quantise.h
SOURCES += \
	src/vocoders/codec2/codebooks.cpp \
	src/vocoders/codec2/codec2.cpp \
	src/vocoders/codec2/kiss_fft.cpp \
	src/vocoders/codec2/lpc.cpp \
	src/vocoders/codec2/nlp.cpp \
	src/vocoders/codec2/pack.cpp \
	src/vocoders/codec2/qbase.cpp \
	src/vocoders/codec2/quantise.cpp
}
contains(DEFINES, USE_EXTERNAL_CODEC2){
LIBS += -lcodec2
}
!contains(DEFINES, VOCODER_PLUGIN){
HEADERS += \
	src/vocoders/mbe/mbevocoder.h \
	src/vocoders/mbe/vocoder_plugin.h \
	src/vocoders/mbe/vocoder_plugin_api.h \
	src/vocoders/mbe/vocoder_tables.h
SOURCES += \
	src/vocoders/mbe/vocoder_plugin.cpp
}

android:HEADERS += src/hardware/androidserialport.h
HEADERS += src/hardware/serialambe.h src/hardware/serialmodem.h
win32 {
    SOURCES += src/hardware/winportname.cpp
    HEADERS += src/hardware/winportname.h
    LIBS += -lsetupapi -lcfgmgr32
}
# Android version name/code come from DIGISPOTTALK_VERSION at the top of this file.
android:ANDROID_VERSION_NAME = $$DIGISPOTTALK_VERSION
android:ANDROID_VERSION_CODE = $$DIGISPOTTALK_VERSION_CODE
# The SDK levels are read by scripts/build-android.sh (androiddeployqt --android-platform)
# and the CI workflow, so this is the only place to change them.
android:ANDROID_MIN_SDK_VERSION = 31
android:ANDROID_TARGET_SDK_VERSION = 36
android:ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android
# Qt's Android TLS plugin dlopens OpenSSL 3. Hoseline (the live scanner) is HTTPS,
# so without these libraries the scan page never leaves "Connecting…".
android:ANDROID_EXTRA_LIBS += \
    $$PWD/third_party/android_openssl/arm64-v8a/libcrypto_3.so \
    $$PWD/third_party/android_openssl/arm64-v8a/libssl_3.so \
    $$PWD/third_party/sherpa-onnx/lib/android-arm64-v8a/libonnxruntime.so \
    $$PWD/third_party/sherpa-onnx/lib/android-arm64-v8a/libsherpa-onnx-c-api.so

contains(DEFINES, USE_FLITE){
	LIBS += -lflite_cmu_us_slt -lflite_cmu_us_kal16 -lflite_cmu_us_awb -lflite_cmu_us_rms -lflite_usenglish -lflite_cmulex -lflite -lasound
}
contains(DEFINES, USE_MD380_VOCODER){
	LIBS += -lmd380_vocoder -Xlinker --section-start=.firmware=0x0800C000 -Xlinker  --section-start=.sram=0x20000000
}
