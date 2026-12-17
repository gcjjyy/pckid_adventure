#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
"${CC:-cc}" -std=c99 -Wall -Wextra -Iengine -Igame tests/camera.c \
    game/world.c game/maps.c engine/body.c engine/camera.c -o build/camera-test
build/camera-test
"${CC:-cc}" -std=c99 -Wall -Wextra -Iengine -Igame tests/jump.c \
    game/world.c game/maps.c engine/body.c engine/camera.c -o build/jump-test
build/jump-test
"${CC:-cc}" -std=c99 -Wall -Wextra -D__far= -ffunction-sections -Wl,--gc-sections \
    -Iengine -Igame tests/flow.c game/world.c game/maps.c game/stage.c engine/body.c \
    -o build/flow-test
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flow="$PWD/build/flow-test"
(cd "$tmp" && "$flow")
node tests/music.js
python3 tests/font/check.py
