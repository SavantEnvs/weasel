#!/usr/bin/env bash
#
# mayhem/build.sh — build weasel's IPC response parser (WeaselIPC/) on Linux.
#
# Upstream builds only on Windows (MSBuild / xmake, MSVC, ATL, Boost). The response parser is
# portable C++ over Boost.Serialization, so it is compiled here as one unity TU
# (mayhem/weasel_ipc_unity.cpp) against a small Win32 type shim (mayhem/shim/) — no upstream
# file is modified. Outputs (all under /mayhem/mayhem/build, gitignored by upstream's `build`):
#   fuzz_response_parser              libFuzzer target (ASan+UBSan, DWARF 3)
#   fuzz_response_parser-standalone   run-once reproducer
#   test_response_parser              functional known-answer tests (normal flags), run by test.sh
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"

cd "$SRC"
OUT="$SRC/mayhem/build"
mkdir -p "$OUT"

INC=(-I"$SRC/mayhem/shim" -I"$SRC/include" -I"$SRC/WeaselIPC")
STD=(-std=c++17 -Wno-everything)
LIBS=(-lboost_wserialization -lboost_serialization)

# 1) The project (the parser unity TU) + harness, sanitized and with DWARF 3.
FFLAGS=($SANITIZER_FLAGS $DEBUG_FLAGS -O1)
$CXX "${STD[@]}" "${FFLAGS[@]}" -fsanitize=fuzzer-no-link "${INC[@]}" -c mayhem/weasel_ipc_unity.cpp -o "$OUT/weasel_ipc.o"
$CXX "${STD[@]}" "${FFLAGS[@]}" -fsanitize=fuzzer-no-link "${INC[@]}" -c mayhem/fuzz_response_parser.cpp -o "$OUT/fuzz_response_parser.o"
$CXX "${STD[@]}" "${FFLAGS[@]}" "${INC[@]}" -c mayhem/shim/stubs.cpp -o "$OUT/stubs.o"
$CXX "${FFLAGS[@]}" -c mayhem/lsan_off.cc -o "$OUT/lsan_off.o"

# 2) libFuzzer binary + standalone reproducer.
$CXX "${FFLAGS[@]}" $LIB_FUZZING_ENGINE "$OUT/fuzz_response_parser.o" "$OUT/weasel_ipc.o" \
  "$OUT/stubs.o" "$OUT/lsan_off.o" "${LIBS[@]}" -o "$OUT/fuzz_response_parser"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"
$CXX "${FFLAGS[@]}" "$OUT/standalone_main.o" "$OUT/fuzz_response_parser.o" "$OUT/weasel_ipc.o" \
  "$OUT/stubs.o" "$OUT/lsan_off.o" "${LIBS[@]}" -o "$OUT/fuzz_response_parser-standalone"

# 3) Functional tests with normal flags (no sanitizers).
$CXX "${STD[@]}" -O1 $COVERAGE_FLAGS "${INC[@]}" -I"$SRC/mayhem" mayhem/test_response_parser.cpp \
  mayhem/shim/stubs.cpp "${LIBS[@]}" -o "$OUT/test_response_parser"
