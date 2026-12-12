#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
if [ "$#" != 2 ]; then
    printf '%s\n' 'Usage: DPF_PATH=/path/to/DPF ZIG=zig desktop/build-vst3.sh <zig-target> <binary-output>'
    exit 2
fi
DPF_PATH="${DPF_PATH:-desktop/third-party/DPF}"
dpf="$(cd "$DPF_PATH" && pwd)"
src=plugins/CFSynthex/src
"${ZIG:-zig}" c++ -std=c++17 -O2 -DNDEBUG -fvisibility=hidden -target "$1" -shared \
    -DDISTRHO_PLUGIN_TARGET_VST3 -Idesktop -Iframework -I"$src" -I"$dpf/distrho" \
    desktop/CFSynthexVST3.cpp "$dpf/distrho/DistrhoPluginMain.cpp" \
    "$src/engine_synth.cpp" "$src/engine_voice.cpp" "$src/Effects.cpp" \
    "$src/TapeDelay2.cpp" "$src/BBDDelayLine.cpp" -o "$2"
