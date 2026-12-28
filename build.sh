#!/bin/sh
# Builds LeonidaSpeedoworks.asi on Linux with mingw-w64 (posix threads) and python3.
set -e
cd "$(dirname "$0")"
mkdir -p build
python3 gen.py cars.txt src/dials.inc
x86_64-w64-mingw32-g++-posix -std=c++20 -O3 -march=x86-64-v2 -ffast-math -fno-finite-math-only -Wall -Wextra -Wno-cast-function-type -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 \
  -isystem sdk -shared -static -s src/plugin.cpp -o build/LeonidaSpeedoworks.asi
ls -l build/LeonidaSpeedoworks.asi
