#!/bin/sh
set -eu
cd "$(dirname "$0")"
cache="$HOME/.cache/pckid/dosbox"
if [ -n "${DOSBOX:-}" ]; then
    emulator=$DOSBOX
elif command -v dosbox >/dev/null 2>&1; then
    emulator=dosbox
elif [ -x "$cache/dosbox" ]; then
    emulator="$cache/dosbox"
    export LD_LIBRARY_PATH="$cache/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
else
    echo 'Set DOSBOX to the DOSBox executable.' >&2
    exit 1
fi
game=PCKID
if [ "${1:-}" = test ]; then
    game='PCKID /TEST'
    export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
    mkdir -p build/check
    cp dist/PCKID.EXE dist/*.VGA dist/*.PAK dist/*.PAN dist/*.OPL dist/DEMO.KEY build/check/
    : > build/check/RESULT.TXT
    drive=build/check
else
    drive=dist
fi
"$emulator" -conf dosbox.conf -c "mount c $drive" -c 'c:' -c "$game" -c 'exit'
if [ "$drive" = build/check ]; then
    cat build/check/RESULT.TXT
    grep -q '^PASS ' build/check/RESULT.TXT
fi
