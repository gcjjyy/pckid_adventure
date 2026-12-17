#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
"${CC:-cc}" -std=c99 -Wall -Wextra -Iengine -Igame tests/camera.c \
    game/world.c game/maps.c engine/body.c engine/camera.c -o build/camera-test
build/camera-test
node tests/music.js
python3 tests/font/check.py
