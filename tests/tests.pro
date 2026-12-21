# Unit tests for the FEC / CRC / hash helpers. These compile the repo sources
# directly and need nothing from Mode, QML or the audio stack.
# Build: tests/run-tests.sh (or qmake tests/tests.pro && make && make check).
TEMPLATE = app
TARGET = tst_codecs
QT = core testlib
CONFIG += console testcase c++17 warn_on
CONFIG -= app_bundle

ROOT = $$PWD/..
INCLUDEPATH += $$ROOT/src/fec $$ROOT/src/app

SOURCES += \
    tst_codecs.cpp \
    $$ROOT/src/fec/cbptc19696.cpp \
    $$ROOT/src/fec/cgolay2087.cpp \
    $$ROOT/src/fec/chamming.cpp \
    $$ROOT/src/fec/crs129.cpp \
    $$ROOT/src/fec/Golay24128.cpp \
    $$ROOT/src/fec/CRCenc.cpp \
    $$ROOT/src/fec/SHA256.cpp \
    $$ROOT/src/fec/YSFConvolution.cpp \
    $$ROOT/src/fec/M17Convolution.cpp \
    $$ROOT/src/fec/YSFFICH.cpp
