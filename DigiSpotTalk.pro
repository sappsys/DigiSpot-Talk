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
# is derived from these two lines. scripts/check-versions.sh verifies that.
#   DIGISPOTTALK_UPSTREAM_VERSION  upstream DroidStar release this line tracks
#   DIGISPOTTALK_LETTER            shared Android + Windows product letter, a..z
# Package code = upstream digits * 100 + letter index (a = 1):
#   0.45.07a -> 450701, 0.45.07d -> 450704, 0.45.08a -> 450801.
# ---------------------------------------------------------------------------
DIGISPOTTALK_UPSTREAM_VERSION = 0.45.07
DIGISPOTTALK_LETTER = f

DS_VERSION_PARTS = $$split(DIGISPOTTALK_UPSTREAM_VERSION, .)
DS_VERSION_DIGITS = $$member(DS_VERSION_PARTS, 1)$$member(DS_VERSION_PARTS, 2)
DS_LETTERS = a b c d e f g h i j k l m n o p q r s t u v w x y z
DS_LETTER_INDEX =
DS_COUNTER = 0
for(ds_l, DS_LETTERS) {
    DS_COUNTER = $$num_add($$DS_COUNTER, 1)
    equals(ds_l, $$DIGISPOTTALK_LETTER): DS_LETTER_INDEX = $$DS_COUNTER
}
isEmpty(DS_LETTER_INDEX): error("DIGISPOTTALK_LETTER must be a single letter a..z")
lessThan(DS_LETTER_INDEX, 10): DS_LETTER_INDEX = 0$$DS_LETTER_INDEX
DIGISPOTTALK_VERSION = $${DIGISPOTTALK_UPSTREAM_VERSION}$${DIGISPOTTALK_LETTER}
DIGISPOTTALK_VERSION_CODE = $${DS_VERSION_DIGITS}$${DS_LETTER_INDEX}

VERSION = $$DIGISPOTTALK_UPSTREAM_VERSION
win32:RC_ICONS = images/digispottalk.ico
win32:QMAKE_TARGET_PRODUCT = DigiSpot Talk
win32:QMAKE_TARGET_DESCRIPTION = DigiSpot Talk
win32:QMAKE_TARGET_COMPANY = M8NLR
# Same product letter as Android for this line. Packaging lives in windows/.
win32:DEFINES += APP_VERSION=\\\"$${DIGISPOTTALK_VERSION}\\\"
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

SOURCES += \
        CRCenc.cpp \
        vuidupdater.cpp \
        LogHandler.cpp \
       Golay24128.cpp \
        M17Convolution.cpp \
        SHA256.cpp \
        YSFConvolution.cpp \
        YSFFICH.cpp \
        AudioEnhancer.cpp \
        audioengine.cpp \
        cbptc19696.cpp \
        cgolay2087.cpp \
        chamming.cpp \
        crs129.cpp \
        dcs.cpp \
        DmrDataCodec.cpp \
        DmrSmsManager.cpp \
        dmr.cpp \
        digispottalk.cpp \
        pttbuttonmanager.cpp \
        pttclassifier.cpp \
        httpmanager.cpp \
        iax.cpp \
        imbe_vocoder/aux_sub.cc \
        imbe_vocoder/basicop2.cc \
        imbe_vocoder/ch_decode.cc \
        imbe_vocoder/ch_encode.cc \
        imbe_vocoder/dc_rmv.cc \
        imbe_vocoder/decode.cc \
        imbe_vocoder/dsp_sub.cc \
        imbe_vocoder/encode.cc \
        imbe_vocoder/imbe_vocoder.cc \
        imbe_vocoder/imbe_vocoder_impl.cc \
        imbe_vocoder/math_sub.cc \
        imbe_vocoder/pe_lpf.cc \
        imbe_vocoder/pitch_est.cc \
        imbe_vocoder/pitch_ref.cc \
        imbe_vocoder/qnt_sub.cc \
        imbe_vocoder/rand_gen.cc \
        imbe_vocoder/sa_decode.cc \
        imbe_vocoder/sa_encode.cc \
        imbe_vocoder/sa_enh.cc \
        imbe_vocoder/tbls.cc \
        imbe_vocoder/uv_synt.cc \
        imbe_vocoder/v_synt.cc \
        imbe_vocoder/v_uv_det.cc \
        m17.cpp \
        main.cpp \
        mode.cpp \
        nxdn.cpp \
        p25.cpp \
        ref.cpp \
        xrf.cpp \
        ysf.cpp \
        QsoReplayEngine.cpp \
        QsoReplayPlayer.cpp \
        ReplayWavWriter.cpp \
        TranscriptionEngine.cpp \
        NetReminderManager.cpp \
        appupdate.cpp \
        configbackup.cpp \
        third_party/whisper/whisper.cpp \
        third_party/whisper/ggml.c \
        third_party/whisper/ggml-alloc.c \
        third_party/whisper/ggml-backend.c \
        third_party/whisper/ggml-quants.c
# Android-specific source files
android:QT += core-private
android:SOURCES += androidserialport.cpp android_platform.cpp

# Platform notification hooks for desktop (Windows / Linux)
!android:SOURCES += desktop_platform.cpp
# Saved-password protection (secretstore.h): Android Keystore via SecretStore.java, Windows DPAPI,
# plaintext fallback elsewhere.
HEADERS += secretstore.h settingsimport.h
win32:LIBS += -lcrypt32

SOURCES += serialambe.cpp serialmodem.cpp secretstore.cpp


resources.files = main.qml fontawesome-webfont.ttf \
                  qtquickcontrols2.conf \
                  images/digispottalk.png \
                  images/digispottalk_logo.png \
                  images/digispottalk_logo_white.png \
                  ui2026/App2026.qml \
                  ui2026/theme/Tokens.qml \
                  ui2026/components/AppCard.qml \
                  ui2026/components/DrawerItem.qml \
                  ui2026/components/CollapsibleSection.qml \
                  ui2026/components/SearchableComboSheet.qml \
                  ui2026/components/AppTextField.qml \
                  ui2026/components/FormField.qml \
                  ui2026/components/ToggleRow.qml \
                  ui2026/components/ToggleInfoCard.qml \
                  ui2026/components/ChipToggle.qml \
                  ui2026/components/SegmentedControl.qml \
                  ui2026/components/AppButton.qml \
                  ui2026/components/HeaderAction.qml \
                  ui2026/components/Toast.qml \
                  ui2026/components/TxButton.qml \
                  ui2026/components/AppDialog.qml \
                  ui2026/components/ChatAvatar.qml \
                  ui2026/components/ChatPill.qml \
                  ui2026/components/RoundIconButton.qml \
                  ui2026/components/ReplayPlayerBar.qml \
                  ui2026/components/PttButtonAddSheet.qml \
                  ui2026/components/AuthCheckSheet.qml \
                  ui2026/components/RecentTgSheet.qml \
                  ui2026/components/TxEdgeGlow.qml \
                  ui2026/pages/MainPage.qml \
                  ui2026/pages/SimplePage.qml \
                  ui2026/pages/ScanPage.qml \
                  ui2026/pages/MessagesPage.qml \
                  ui2026/pages/SettingsPage.qml \
                  ui2026/pages/QsoPage.qml \
                  ui2026/pages/NetsPage.qml \
                  ui2026/pages/LogPage.qml \
                  ui2026/pages/HostsPage.qml \
                  ui2026/pages/AboutPage.qml \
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
	CRCenc.h \
	DMRDefines.h \
	vuidupdater.h \
	LogHandler.h \
	pttbuttonmanager.h \
	pttclassifier.h \
     Golay24128.h \
	M17Convolution.h \
	M17Defines.h \
	MMDVMDefines.h \
	SHA256.h \
	YSFConvolution.h \
	YSFFICH.h \
	AudioEnhancer.h \
	audioengine.h \
	cbptc19696.h \
	cgolay2087.h \
	chamming.h \
	crs129.h \
	dcs.h \
	DmrDataCodec.h \
	DmrSmsManager.h \
	dmr.h \
	digispottalk.h \
	httpmanager.h \
	iax.h \
	iaxdefines.h \
	imbe_vocoder/aux_sub.h \
	imbe_vocoder/basic_op.h \
	imbe_vocoder/ch_decode.h \
	imbe_vocoder/ch_encode.h \
	imbe_vocoder/dc_rmv.h \
	imbe_vocoder/decode.h \
	imbe_vocoder/dsp_sub.h \
	imbe_vocoder/encode.h \
	imbe_vocoder/globals.h \
	imbe_vocoder/imbe.h \
	imbe_vocoder/imbe_vocoder.h \
	imbe_vocoder/imbe_vocoder_api.h \
	imbe_vocoder/imbe_vocoder_impl.h \
	imbe_vocoder/math_sub.h \
	imbe_vocoder/pe_lpf.h \
	imbe_vocoder/pitch_est.h \
	imbe_vocoder/pitch_ref.h \
	imbe_vocoder/qnt_sub.h \
	imbe_vocoder/rand_gen.h \
	imbe_vocoder/sa_decode.h \
	imbe_vocoder/sa_encode.h \
	imbe_vocoder/sa_enh.h \
	imbe_vocoder/tbls.h \
	imbe_vocoder/typedef.h \
	imbe_vocoder/typedefs.h \
	imbe_vocoder/uv_synt.h \
	imbe_vocoder/v_synt.h \
	imbe_vocoder/v_uv_det.h \
	m17.h \
	mode.h \
	nxdn.h \
	p25.h \
	ref.h \
	vocoder_plugin.h \
	xrf.h \
	ysf.h \
        QsoReplayCapture.h \
        QsoReplayEngine.h \
        QsoReplayPlayer.h \
        ReplayFileWriter.h \
        TranscriptionEngine.h \
        NetReminderManager.h \
        platform_notifications.h \
        third_party/whisper/whisper.h \
        third_party/whisper/ggml.h \
        third_party/whisper/ggml-alloc.h \
        third_party/whisper/ggml-backend.h \
        third_party/whisper/ggml-backend-impl.h \
        third_party/whisper/ggml-impl.h \
        third_party/whisper/ggml-quants.h

!contains(DEFINES, USE_EXTERNAL_CODEC2){
HEADERS += \
	codec2/codec2_api.h \
	codec2/codec2_internal.h \
	codec2/defines.h \
	codec2/kiss_fft.h \
	codec2/lpc.h \
	codec2/nlp.h \
	codec2/qbase.h \
	codec2/quantise.h
SOURCES += \
	codec2/codebooks.cpp \
	codec2/codec2.cpp \
	codec2/kiss_fft.cpp \
	codec2/lpc.cpp \
	codec2/nlp.cpp \
	codec2/pack.cpp \
	codec2/qbase.cpp \
	codec2/quantise.cpp
}
contains(DEFINES, USE_EXTERNAL_CODEC2){
LIBS += -lcodec2
}
!contains(DEFINES, VOCODER_PLUGIN){
HEADERS += \
	mbe/mbevocoder.h \
	mbe/vocoder_plugin.h \
	mbe/vocoder_plugin_api.h \
	mbe/vocoder_tables.h
SOURCES += \
	mbe/vocoder_plugin.cpp
}

android:HEADERS += androidserialport.h
HEADERS += serialambe.h serialmodem.h
# Android version name/code come from DIGISPOTTALK_VERSION at the top of this file.
android:ANDROID_VERSION_NAME = $$DIGISPOTTALK_VERSION
android:ANDROID_VERSION_CODE = $$DIGISPOTTALK_VERSION_CODE
android:DEFINES += APP_VERSION=\\\"$${DIGISPOTTALK_VERSION}\\\"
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
