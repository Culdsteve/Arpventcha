#!/bin/bash
# Builds Final Battle Story Web into FinalBattleStory/Web/site/. Needs Emscripten (emcc on the PATH).
#   FinalBattleStory/Web/build.sh [path-to-JUCE-8.0.4]
# It shares Arpventcha Web's JUCE patches and objects (build-web/) and adds Bardbarian's orchestra
# (Engine/Bard, compiled with its namespace renamed so both engines fit in one program).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
FBS="$(dirname "$HERE")"
ROOT="$(dirname "$FBS")"
AWEB="$ROOT/Web"
OBJ="$ROOT/build-web"
mkdir -p "$OBJ/fbs"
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
# the style profiles, embedded as a string
{ printf 'R"FBSJSON('; cat "$HERE/styles.json"; printf ')FBSJSON"\n'; } > "$OBJ/fbs/StyleData.inc.new"
cmp -s "$OBJ/fbs/StyleData.inc.new" "$OBJ/fbs/StyleData.inc" || mv "$OBJ/fbs/StyleData.inc.new" "$OBJ/fbs/StyleData.inc"
FLAGS="-std=c++17 -O2 -DNDEBUG -include $AWEB/web-prefix.h -I$AWEB -I$JUCE/modules -I$ROOT/Source -I$ROOT/ThirdParty/shine -I$OBJ/fbs -fexceptions"
OBJS=()
compile() {   # source object [extra flags]
    if [ ! -f "$2" ] || [ "$1" -nt "$2" ] || [ "$AWEB/WebAppConfig.h" -nt "$2" ] || [ "$AWEB/web-prefix.h" -nt "$2" ] || [ "$HERE/StyleComposer.h" -nt "$2" ] || [ "$OBJ/fbs/StyleData.inc" -nt "$2" ]; then
        echo "  $(basename "$1")"; em++ $FLAGS $3 -c "$1" -o "$2"
    fi
    OBJS+=("$2")
}
for m in juce_core juce_events juce_data_structures juce_audio_basics juce_audio_formats juce_dsp; do
    compile "$JUCE/modules/$m/$m.cpp" "$OBJ/$m.o"
done
for e in Theory Clip NameGenerator Generator Song ExtraModes ModeTables Transforms HybridSynth SynthPresets Mixer FxChain ArpPlayer Mp3Writer OfflineRenderer; do
    compile "$ROOT/Source/Engine/$e.cpp" "$OBJ/eng_$e.o"
done
for b in OrchestraEngine HybridSynth DrumKit SynthPresets; do
    compile "$FBS/Engine/Bard/$b.cpp" "$OBJ/fbs/bard_$b.o" "-Darp=bbarp"
done
compile "$HERE/BardBridge.cpp" "$OBJ/fbs/BardBridge.o" "-Darp=bbarp"
for c in "$ROOT"/ThirdParty/shine/*.c; do
    o="$OBJ/shine_$(basename "$c" .c).o"
    if [ ! -f "$o" ] || [ "$c" -nt "$o" ]; then echo "  $(basename "$c")"; emcc -O2 -I"$ROOT/ThirdParty/shine" -c "$c" -o "$o"; fi
    OBJS+=("$o")
done
compile "$AWEB/JuceWasmGlue.cpp" "$OBJ/JuceWasmGlue.o"
compile "$HERE/StyleComposer.cpp" "$OBJ/fbs/StyleComposer.o"
compile "$HERE/FbsWeb.cpp" "$OBJ/fbs/FbsWeb.o"
mkdir -p "$HERE/site"
echo "  linking"
em++ -O2 -fexceptions "${OBJS[@]}" -o "$HERE/site/finalbattlestory.js" \
    -lembind -sMODULARIZE=1 -sEXPORT_NAME=FinalBattleStoryEngine -sENVIRONMENT=web,worker,node \
    -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=64MB -sSTACK_SIZE=1MB \
    -sEXPORTED_RUNTIME_METHODS=FS
cp "$HERE"/www/* "$HERE/site/"
echo "Built $HERE/site"
