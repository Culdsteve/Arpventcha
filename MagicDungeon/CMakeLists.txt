# Magic Dungeon: VST3 + standalone app (Windows, macOS, Linux). Configure from this folder:
#   cmake -S MagicDungeon -B build-md && cmake --build build-md --config Release
cmake_minimum_required(VERSION 3.22)
project(MagicDungeon VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
if (APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
endif()

get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

file(GLOB SHINE_SOURCES "${ROOT}/ThirdParty/shine/*.c")
add_library(md_shine STATIC ${SHINE_SOURCES})
target_include_directories(md_shine PUBLIC "${ROOT}/ThirdParty/shine")
if (MSVC)
    target_compile_options(md_shine PRIVATE /W0)
    target_compile_definitions(md_shine PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(md_shine PRIVATE -w)
endif()

set(MD_FORMATS VST3 Standalone)
if (APPLE)
    list(APPEND MD_FORMATS AU)
endif()

juce_add_plugin(MagicDungeon
    VERSION ${PROJECT_VERSION}
    COMPANY_NAME "Arpventcha"
    PRODUCT_NAME "Magic Dungeon"
    BUNDLE_ID "com.arpventcha.magicdungeon"
    PLUGIN_MANUFACTURER_CODE Arpv
    PLUGIN_CODE MgDn
    FORMATS ${MD_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth Generator
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    DESCRIPTION "Fantasy dungeon ambience and loop generator")

target_sources(MagicDungeon PRIVATE
    ${ROOT}/Source/Engine/Theory.cpp
    ${ROOT}/Source/Engine/Clip.cpp
    ${ROOT}/Source/Engine/NameGenerator.cpp
    ${ROOT}/Source/Engine/Generator.cpp
    ${ROOT}/Source/Engine/Song.cpp
    ${ROOT}/Source/Engine/ExtraModes.cpp
    ${ROOT}/Source/Engine/ModeTables.cpp
    ${ROOT}/Source/Engine/Transforms.cpp
    ${ROOT}/Source/Engine/HybridSynth.cpp
    ${ROOT}/Source/Engine/SynthPresets.cpp
    ${ROOT}/Source/Engine/Mixer.cpp
    ${ROOT}/Source/Engine/FxChain.cpp
    ${ROOT}/Source/Engine/ArpPlayer.cpp
    ${ROOT}/Source/Engine/Mp3Writer.cpp
    ${ROOT}/Source/Engine/OfflineRenderer.cpp
    ${ROOT}/Web/GrainSynth.cpp
    ${ROOT}/Web/AnalogSynth.cpp
    ${ROOT}/Web/AdditiveSynth.cpp
    ${ROOT}/Web/FmSynth.cpp
    Engine/DungeonComposer.cpp
    Engine/DungeonPresets.cpp
    Engine/Atmosphere.cpp
    Engine/WavetableSynth.cpp
    Engine/PhaseDistSynth.cpp
    Engine/DungeonCore.cpp
    Plugin/PluginProcessor.cpp
    Plugin/PluginEditor.cpp)

target_include_directories(MagicDungeon PRIVATE "${ROOT}/Source" "${ROOT}/Web" Engine Plugin)

target_compile_definitions(MagicDungeon PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_STANDALONE_FILTER_WINDOW_USE_KIOSK_MODE=0)

if (MSVC)
    target_compile_options(MagicDungeon PRIVATE /bigobj)
endif()

target_link_libraries(MagicDungeon
    PRIVATE
        md_shine
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)
