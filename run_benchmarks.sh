#!/usr/bin/env bash

MINGW="/c/Users/evrard.mathieu/AppData/Local/Programs/CLion 2026.1/bin/mingw/bin"
export PATH="$MINGW:$PATH"

PROJECT="$(cd "$(dirname "$0")" && pwd)"
BUILD="$PROJECT/cmake-build-debug"

echo "Compiling benchmark with -O2..."
g++ -std=c++20 -O2 -I"$PROJECT/include" \
    "$PROJECT/src/benchmark.cpp" \
    "$PROJECT/src/OrderBook.cpp" \
    "$PROJECT/src/OrderBookMap.cpp" \
    -o "$BUILD/benchmark.exe"

"$BUILD/benchmark.exe"
