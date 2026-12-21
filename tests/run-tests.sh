#!/usr/bin/env bash
# Build and run the codec unit tests on the host Qt kit.
# Usage: tests/run-tests.sh [testlib args]   (QT_HOST defaults to /opt/Qt/6.11.3/gcc_64)
#        SANITIZE=1 tests/run-tests.sh       (AddressSanitizer + UBSan build in build/tests-asan)
# Exits non-zero if the build or any test fails.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
QT_HOST=${QT_HOST:-/opt/Qt/6.11.3/gcc_64}
qmake=$QT_HOST/bin/qmake
if [[ ! -x $qmake ]]; then
    echo "Missing qmake: $qmake (set QT_HOST)" >&2
    exit 1
fi
extra=()
default_build=$root/build/tests
if [[ ${SANITIZE:-0} == 1 ]]; then
    san='-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined'
    extra=("QMAKE_CXXFLAGS+=$san" "QMAKE_LFLAGS+=$san")
    default_build=$root/build/tests-asan
fi
build=${TEST_BUILD_DIR:-$default_build}
mkdir -p "$build"
cd "$build"
"$qmake" "$root/tests/tests.pro" CONFIG+=debug ${extra[@]+"${extra[@]}"}
jobs=$(nproc 2>/dev/null || echo 2)
make -j"$jobs"
# Debug build keeps the codec asserts active.
QT_QPA_PLATFORM=offscreen ./tst_codecs "$@"
