#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
"${CC:-cc}" -std=c99 -O2 -Wall -Wextra -Iengine -Igame \
    tests/route.c game/world.c game/maps.c engine/body.c -o build/route
exec build/route
