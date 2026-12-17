#!/bin/sh
set -eu
cd "$(dirname "$0")"
export WATCOM=${WATCOM:-"$HOME/.cache/pckid/watcom"}
export PATH="$WATCOM/binl64:$WATCOM/binl:$PATH"
export INCLUDE="$WATCOM/h"
mkdir -p dist build
if [ "${1:-}" != code ]; then
    node tools/pack.js
    node tools/font.js
    node tools/vgm.js
    tests/route.sh
    cp build/route.bin dist/DEMO.KEY
fi
cd build
set --
for src in ../engine/*.c ../game/*.c; do
    wcc -q -bt=dos -ms -3 -ox -s -w4 -we -i=../engine -i=../game "$src"
    obj=${src##*/}
    set -- "$@" "${obj%.c}.o"
done
wlink system dos option quiet,stack=8192,map=pckid.map name ../dist/PCKID.EXE file { "$@" }
