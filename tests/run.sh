#!/bin/sh
# Needs mingw-w64 and wine64. run.sh [other|film]
set -e
cd "$(dirname "$0")/.."
python3 - <<'P'
import re,runpy,sys
src=open('gen.py').read().split('ELECTRIC=')[0];ns={'__file__':'gen.py'};exec(src,ns)
n=[l.split('|')[0].strip() for l in open('cars.txt') if '|' in l and l[0] not in '#@']
with open('tests/keys.inc','w') as o:
    for k in n+['mycar']:o.write('static constexpr uint64_t K_%s = 0x%016Xull;\n'%(k,ns['key'](k.encode())))
    o.write('static constexpr uint64_t kAll[] = {'+', '.join('K_'+k for k in n)+'};\n')
P
sed -i 's/K_216cstreamer/K_216cstreamer/' tests/keys.inc
x86_64-w64-mingw32-g++-posix -std=c++20 -O2 -isystem sdk -Itests -Wno-cast-function-type -static tests/host_test.cpp -o build/host_test.exe
x86_64-w64-mingw32-gcc -shared -O2 tests/pad.c -o build/xinput1_4.dll
# Two halves at a time, each in a folder of its own.
one() { mkdir -p "build/$1" && cp build/host_test.exe build/LeonidaSpeedoworks.asi build/xinput1_4.dll "build/$1/" && (cd "build/$1" && env -i HOME="$HOME" PATH=/usr/bin:/bin WINEPREFIX=/tmp/wpk WINEDEBUG=-all WINEDLLOVERRIDES=xinput1_4=n timeout 110 "${WINE:-/usr/lib/wine/wine64}" host_test.exe "$1"); }
if [ -n "$1" ]; then one "$1"; else one first > build/first.log 2>&1 & one other > build/other.log 2>&1 & one second; wait; cat build/first.log build/other.log; fi
