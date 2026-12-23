#!/bin/bash
# Builds Baroque Fantasy Web into BaroqueFantasy/Web/site/. Needs Emscripten (emcc on the PATH).
#   BaroqueFantasy/Web/build.sh [path-to-JUCE-8.0.4]
# It shares Arpventcha Web's JUCE patches and objects (build-web/) and adds the baroque composer, the Arcana synth and the Aether granular synth.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
APP="$(dirname "$HERE")"
ROOT="$(dirname "$APP")"
AWEB="$ROOT/Web"
OBJ="$ROOT/build-web"
mkdir -p "$OBJ/bq"
JUCE_SRC="$1"
if [ -z "$JUCE_SRC" ]; then
    JUCE_SRC="$OBJ/JUCE-src"
    [ -d "$JUCE_SRC/modules" ] || git clone --depth 1 --branch 8.0.4 https://github.com/juce-framework/JUCE.git "$JUCE_SRC"
fi
JUCE="$OBJ/juce-wasm"
if [ ! -f "$JUCE/.patched" ]; then
    rm -rf "$JUCE"; mkdir -p "$JUCE"
    cp -r "$JUCE_SRC/modules" "$JUCE/"
    bash "$AWEB/patch-juce.sh" "$JUCE"
    touch "$JUCE/.patched"
fi
FLAGS="-std=c++17 -O2 -DNDEBUG -include $AWEB/web-prefix.h -I$AWEB -I$JUCE/modules -I$ROOT/Source -I$ROOT/ThirdParty/shine -fexceptions"
OBJS=()
compile() {   # source object
    if [ ! -f "$2" ] || [ "$1" -nt "$2" ] || [ "$AWEB/WebAppConfig.h" -nt "$2" ] || [ "$AWEB/web-prefix.h" -nt "$2" ] || [ "$HERE/BaroqueComposer.h" -nt "$2" ] || [ "$HERE/ArcanaSynth.h" -nt "$2" ] || [ "$HERE/GrainSynth.h" -nt "$2" ]; then
        echo "  $(basename "$1")"; em++ $FLAGS -c "$1" -o "$2"
    fi
    OBJS+=("$2")
}
for m in juce_core juce_events juce_data_structures juce_audio_basics juce_audio_formats juce_dsp; do
    compile "$JUCE/modules/$m/$m.cpp" "$OBJ/$m.o"
done
for e in Theory Clip NameGenerator Generator Song ExtraModes ModeTables Transforms HybridSynth SynthPresets Mixer FxChain ArpPlayer Mp3Writer OfflineRenderer; do
    compile "$ROOT/Source/Engine/$e.cpp" "$OBJ/eng_$e.o"
done
for c in "$ROOT"/ThirdParty/shine/*.c; do
    o="$OBJ/shine_$(basename "$c" .c).o"
    if [ ! -f "$o" ] || [ "$c" -nt "$o" ]; then echo "  $(basename "$c")"; emcc -O2 -I"$ROOT/ThirdParty/shine" -c "$c" -o "$o"; fi
    OBJS+=("$o")
done
compile "$AWEB/JuceWasmGlue.cpp" "$OBJ/JuceWasmGlue.o"
compile "$HERE/ArcanaSynth.cpp" "$OBJ/bq/ArcanaSynth.o"
compile "$HERE/GrainSynth.cpp" "$OBJ/bq/GrainSynth.o"
compile "$HERE/BaroqueComposer.cpp" "$OBJ/bq/BaroqueComposer.o"
compile "$HERE/BaroqueWeb.cpp" "$OBJ/bq/BaroqueWeb.o"
mkdir -p "$HERE/site"
echo "  linking"
em++ -O2 -fexceptions "${OBJS[@]}" -o "$HERE/site/baroquefantasy.js" \
    -lembind -sMODULARIZE=1 -sEXPORT_NAME=BaroqueFantasyEngine -sENVIRONMENT=web,worker,node \
    -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=64MB -sSTACK_SIZE=1MB \
    -sEXPORTED_RUNTIME_METHODS=FS
cp "$HERE"/www/* "$HERE/site/" 2>/dev/null || true
echo "Built $HERE/site"
