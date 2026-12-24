#!/bin/bash
# Builds Magic Dungeon Web (the engine as WebAssembly) into MagicDungeon/Web/site/. Needs Emscripten.
#   MagicDungeon/Web/build.sh [path-to-JUCE-8.0.4]
# It shares Arpventcha Web's compiled JUCE modules and engine objects (build-web/) and its synths (Web/).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
MD="$(dirname "$HERE")"
ROOT="$(dirname "$MD")"
WEB="$ROOT/Web"
OBJ="$ROOT/build-web"
mkdir -p "$OBJ/md"
JUCE_SRC="$1"
if [ -z "$JUCE_SRC" ]; then
    JUCE_SRC="$OBJ/JUCE-src"
    [ -d "$JUCE_SRC/modules" ] || git clone --depth 1 --branch 8.0.4 https://github.com/juce-framework/JUCE.git "$JUCE_SRC"
fi
JUCE="$OBJ/juce-wasm"
if [ ! -f "$JUCE/.patched" ]; then
    rm -rf "$JUCE"; mkdir -p "$JUCE"
    cp -r "$JUCE_SRC/modules" "$JUCE/"
    bash "$WEB/patch-juce.sh" "$JUCE"
    touch "$JUCE/.patched"
fi
FLAGS="-std=c++17 -O2 -DNDEBUG -include $WEB/web-prefix.h -I$WEB -I$MD/Engine -I$JUCE/modules -I$ROOT/Source -I$ROOT/ThirdParty/shine -fexceptions"
OBJS=()
HEADERS=("$MD"/Engine/*.h "$WEB"/*.h)
newer_header() { for h in "${HEADERS[@]}"; do [ "$h" -nt "$1" ] && return 0; done; return 1; }
compile() {   # source object
    if [ ! -f "$2" ] || [ "$1" -nt "$2" ] || newer_header "$2"; then echo "  $(basename "$1")"; em++ $FLAGS -c "$1" -o "$2"; fi
    OBJS+=("$2")
}
plain() {     # JUCE modules / engine: rebuilt only when their own source changes
    if [ ! -f "$2" ] || [ "$1" -nt "$2" ]; then echo "  $(basename "$1")"; em++ $FLAGS -c "$1" -o "$2"; fi
    OBJS+=("$2")
}
for m in juce_core juce_events juce_data_structures juce_audio_basics juce_audio_formats juce_dsp; do
    plain "$JUCE/modules/$m/$m.cpp" "$OBJ/$m.o"
done
for e in Theory Clip NameGenerator Generator Song ExtraModes ModeTables Transforms HybridSynth SynthPresets Mixer FxChain ArpPlayer Mp3Writer OfflineRenderer; do
    plain "$ROOT/Source/Engine/$e.cpp" "$OBJ/eng_$e.o"
done
for c in "$ROOT"/ThirdParty/shine/*.c; do
    o="$OBJ/shine_$(basename "$c" .c).o"
    if [ ! -f "$o" ] || [ "$c" -nt "$o" ]; then echo "  $(basename "$c")"; emcc -O2 -I"$ROOT/ThirdParty/shine" -c "$c" -o "$o"; fi
    OBJS+=("$o")
done
plain "$WEB/JuceWasmGlue.cpp" "$OBJ/JuceWasmGlue.o"
for s in GrainSynth AnalogSynth AdditiveSynth FmSynth; do compile "$WEB/$s.cpp" "$OBJ/md/$s.o"; done
for s in DungeonComposer DungeonPresets Atmosphere WavetableSynth PhaseDistSynth DungeonCore; do compile "$MD/Engine/$s.cpp" "$OBJ/md/$s.o"; done
compile "$HERE/DungeonWeb.cpp" "$OBJ/md/DungeonWeb.o"
mkdir -p "$HERE/site"
echo "  linking"
em++ -O2 -fexceptions "${OBJS[@]}" -o "$HERE/site/magicdungeon.js" \
    -lembind -sMODULARIZE=1 -sEXPORT_NAME=MagicDungeonEngine -sENVIRONMENT=web,worker,node \
    -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=96MB -sSTACK_SIZE=1MB \
    -sEXPORTED_RUNTIME_METHODS=FS
cp "$HERE"/www/* "$HERE/site/"
echo "Built $HERE/site"
