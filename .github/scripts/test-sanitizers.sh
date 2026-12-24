#!/usr/bin/env bash

# Build unit tests in debug mode with address and undefined behaviour sanitizers and run them
#
# Release builds have Qt assertions compiled out, so problems like access out of range are not
# visible there.
#
# Usage: test-sanitizers.sh [QT_FULL_PATH]

set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD_DIR="${HUGGLE_BUILD_DIR:-${ROOT_DIR}/debug/sanitizers}"
QT_PREFIX="${1:-${QT_ROOT_DIR:-}}"
SANITIZERS="-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"

if [[ -z "${QT_PREFIX}" ]]; then
    echo "Path to Qt 6 is missing; pass it as a parameter or set QT_ROOT_DIR" >&2
    exit 2
fi

cmake -S "${ROOT_DIR}/src" -B "${BUILD_DIR}" \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_CXX_FLAGS="${SANITIZERS}" \
    -DCMAKE_PREFIX_PATH="${QT_PREFIX}" \
    -DQT5_BUILD=OFF \
    -DQT6_BUILD=ON \
    -DWEB_ENGINE=ON \
    -DHUGGLE_TEST=ON \
    -DCMAKE_DISABLE_FIND_PACKAGE_YAML-CPP=ON

cmake --build "${BUILD_DIR}" --target tst_testmain --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}"

# Tests don't free everything they allocate, so leaks can't be checked yet
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1 \
    ctest --test-dir "${BUILD_DIR}" --output-on-failure --no-tests=error
