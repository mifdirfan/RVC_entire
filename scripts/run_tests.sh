#!/usr/bin/env sh
# Configure, build, run all unit tests with CTest, then report coverage.
# Usage: scripts/run_tests.sh [--no-coverage]
#
# Toolchain: MSYS2 UCRT64 GCC (>= 14 required for -fcondition-coverage / MC/DC).
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TOOLCHAIN_BIN="${RVC_TOOLCHAIN_BIN:-/c/msys64/ucrt64/bin}"
BUILD_DIR="$ROOT/build"
export PATH="$TOOLCHAIN_BIN:$PATH"

cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja \
  -DCMAKE_C_COMPILER="$TOOLCHAIN_BIN/gcc.exe" \
  -DCMAKE_CXX_COMPILER="$TOOLCHAIN_BIN/g++.exe" \
  -DCMAKE_MAKE_PROGRAM="$TOOLCHAIN_BIN/ninja.exe" >/dev/null

# Start every run from zero coverage counters.
find "$BUILD_DIR" -name '*.gcda' -delete

cmake --build "$BUILD_DIR"
ctest --test-dir "$BUILD_DIR" --output-on-failure

if [ "${1:-}" != "--no-coverage" ]; then
  python "$ROOT/tools/coverage_report.py" \
    --build-dir "$BUILD_DIR" \
    --gcov "$TOOLCHAIN_BIN/gcov.exe" \
    --source-root "$ROOT" \
    --threshold 90 \
    --markdown "$ROOT/artifacts/Implementation/coverage_report.md"
fi
