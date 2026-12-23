#!/bin/sh
# macOS: treba Xcode (ili Command Line Tools) i CMake.  Linux: vidi pakete u README.md
set -e
cd "$(dirname "$0")"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
echo "GOTOVO: build/LXRX_artefacts/Release/"
