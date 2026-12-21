# Unit tests for the FEC / CRC / hash helpers. These compile the repo sources
# directly and need nothing from Mode, QML or the audio stack.
# Build: tests/run-tests.sh (or qmake tests/tests.pro && make && make check).
TEMPLATE = app
TARGET = tst_codecs
QT = core testlib
CONFIG += console testcase c++17 warn_on
CONFIG -= app_bundle

ROOT = $$PWD/..
INCLUDEPATH += $$ROOT

SOURCES += \
    tst_codecs.cpp \
    $$ROOT/cbptc19696.cpp \
    $$ROOT/cgolay2087.cpp \
    $$ROOT/chamming.cpp \
    $$ROOT/crs129.cpp \
    $$ROOT/Golay24128.cpp \
    $$ROOT/CRCenc.cpp \
    $$ROOT/SHA256.cpp \
    $$ROOT/YSFConvolution.cpp \
    $$ROOT/M17Convolution.cpp \
    $$ROOT/YSFFICH.cpp
