cmake_minimum_required(VERSION 3.22)

project(Arpventcha VERSION 1.11.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(ARPV_BUILD_PLUGIN "Build the VST3 + Standalone plugin" ON)
option(ARPV_BUILD_RENDER_TOOL "Build the headless demo render tool" OFF)
# iPhone / iPad: configure with -G Xcode -DCMAKE_SYSTEM_NAME=iOS. Builds the native Arpventcha app, which
# scans and hosts the AUv3 instruments installed on the device the way AUM and Cubasis do.
if (CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(ARPV_IOS ON)
else()
    set(ARPV_IOS OFF)
endif()

if (APPLE AND NOT ARPV_IOS)
    set(ARPV_MOBILE_APP_DEFAULT ON)
else()
    set(ARPV_MOBILE_APP_DEFAULT OFF)
endif()
option(ARPV_BUILD_MOBILE_APP "Also build Arpventcha Mobile (VST3/AU/app in the big-button layout)" ${ARPV_MOBILE_APP_DEFAULT})

if (ARPV_IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "" FORCE)
    set(ARPV_BUILD_MOBILE_APP OFF CACHE BOOL "" FORCE)
elseif (APPLE)
    # one Universal download for Apple silicon and Intel Macs
    if (NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

# ---------------------------------------------------------------- shine (MP3)
add_library(shine_mp3 STATIC
    ThirdParty/shine/bitstream.c
    ThirdParty/shine/huffman.c
    ThirdParty/shine/l3bitstream.c
    ThirdParty/shine/l3loop.c
    ThirdParty/shine/l3mdct.c
    ThirdParty/shine/l3subband.c
    ThirdParty/shine/layer3.c
    ThirdParty/shine/reservoir.c
    ThirdParty/shine/tables.c)
target_include_directories(shine_mp3 PUBLIC ThirdParty/shine)
if (MSVC)
    target_compile_options(shine_mp3 PRIVATE /W0)
    target_compile_definitions(shine_mp3 PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(shine_mp3 PRIVATE -w)
endif()

set(ARPV_ENGINE_SOURCES
    Source/Engine/Theory.cpp
    Source/Engine/Clip.cpp
    Source/Engine/NameGenerator.cpp
    Source/Engine/Generator.cpp
    Source/Engine/Song.cpp
    Source/Engine/ExtraModes.cpp
    Source/Engine/ModeTables.cpp
    Source/Engine/HostedPresets.cpp
    Source/Engine/Transforms.cpp
    Source/Engine/HybridSynth.cpp
    Source/Engine/SynthPresets.cpp
    Source/Engine/Mixer.cpp
    Source/Engine/FxChain.cpp
    Source/Engine/ArpPlayer.cpp
    Source/Engine/Mp3Writer.cpp
    Source/Engine/OfflineRenderer.cpp)

# ---------------------------------------------------------------- plugin
if (ARPV_BUILD_PLUGIN)
    set(ARPV_FORMATS VST3 Standalone)
    set(ARPV_IOS_OPTIONS)
    set(ARPV_HOST_VST3 1)
    if (ARPV_IOS)
        # the iPhone / iPad app: hosts AUv3 instruments (VST3 plugins cannot run on iOS)
        set(ARPV_FORMATS Standalone)
        set(ARPV_HOST_VST3 0)
        set(ARPV_IOS_OPTIONS
            BACKGROUND_AUDIO_ENABLED TRUE
            FILE_SHARING_ENABLED TRUE
            DOCUMENT_BROWSER_ENABLED TRUE
            STATUS_BAR_HIDDEN TRUE
            REQUIRES_FULL_SCREEN TRUE
            IPHONE_SCREEN_ORIENTATIONS UIInterfaceOrientationPortrait UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
            IPAD_SCREEN_ORIENTATIONS UIInterfaceOrientationPortrait UIInterfaceOrientationPortraitUpsideDown UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight)
    elseif (APPLE)
        list(APPEND ARPV_FORMATS AU)   # Audio Unit for Logic Pro / GarageBand
    endif()
    juce_add_plugin(Arpventcha
        VERSION ${PROJECT_VERSION}
        COMPANY_NAME "Arpventcha"
        PRODUCT_NAME "Arpventcha"
        BUNDLE_ID "com.arpventcha.arpventcha"
        PLUGIN_MANUFACTURER_CODE Arpv
        PLUGIN_CODE Arpv
        FORMATS ${ARPV_FORMATS}
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES Instrument Synth Generator
        AU_MAIN_TYPE kAudioUnitType_MusicDevice
        DESCRIPTION "Ambient fantasy arpeggio & motif generator"
        ${ARPV_IOS_OPTIONS})

    target_sources(Arpventcha PRIVATE
        ${ARPV_ENGINE_SOURCES}
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/GUI/Themes.cpp
        Source/GUI/PianoRoll.cpp
        Source/GUI/Widgets.cpp
        Source/GUI/SynthPanel.cpp
        Source/GUI/FxPanel.cpp
        Source/GUI/PatternPanel.cpp
        Source/GUI/InstrumentPanel.cpp
        Source/GUI/SaveFolder.cpp
        Source/GUI/AuInstruments.cpp
        Source/GUI/PluginScan.cpp

        Source/GUI/BatchPanel.cpp)

    target_include_directories(Arpventcha PRIVATE Source)

    target_compile_definitions(Arpventcha PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_PLUGINHOST_VST3=${ARPV_HOST_VST3}
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_STANDALONE_FILTER_WINDOW_USE_KIOSK_MODE=0)

    if (APPLE)
        # AU / AUv3 instruments load through our own AUAudioUnit host (Source/Engine/AuV3Format.mm), not
        # JUCE's AU hosting, so the binary needs no macOS-only symbols (remote hosts on iPhone/iPad reject them)
        target_sources(Arpventcha PRIVATE Source/Engine/AuV3Format.mm)
        set_source_files_properties(Source/Engine/AuV3Format.mm PROPERTIES COMPILE_OPTIONS "-fno-objc-arc")
    endif()

    target_link_libraries(Arpventcha
        PRIVATE
            shine_mp3
            juce::juce_audio_utils
            juce::juce_audio_processors
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags)

    # "Arpventcha Mobile": a second plugin (VST3 + AU + app) that always opens in the big-button
    # mobile layout, for using the plugin from a phone (e.g. through a remote-screen app).
    # Its own plugin code, so it installs next to the regular Arpventcha. Built on macOS by default.
    if (ARPV_BUILD_MOBILE_APP)
        juce_add_plugin(ArpventchaMobile
            VERSION ${PROJECT_VERSION}
            COMPANY_NAME "Arpventcha"
            PRODUCT_NAME "Arpventcha Mobile"
            BUNDLE_ID "com.arpventcha.arpventcha.mobile"
            PLUGIN_MANUFACTURER_CODE Arpv
            PLUGIN_CODE ArpM
            FORMATS ${ARPV_FORMATS}
            IS_SYNTH TRUE
            NEEDS_MIDI_INPUT TRUE
            NEEDS_MIDI_OUTPUT TRUE
            IS_MIDI_EFFECT FALSE
            EDITOR_WANTS_KEYBOARD_FOCUS TRUE
            COPY_PLUGIN_AFTER_BUILD FALSE
            VST3_CATEGORIES Instrument Synth Generator
            AU_MAIN_TYPE kAudioUnitType_MusicDevice
            DESCRIPTION "Ambient fantasy arpeggio & motif generator (mobile layout)")
        target_sources(ArpventchaMobile PRIVATE
            ${ARPV_ENGINE_SOURCES}
            Source/PluginProcessor.cpp
            Source/PluginEditor.cpp
            Source/GUI/Themes.cpp
            Source/GUI/PianoRoll.cpp
            Source/GUI/Widgets.cpp
            Source/GUI/SynthPanel.cpp
            Source/GUI/FxPanel.cpp
            Source/GUI/PatternPanel.cpp
            Source/GUI/InstrumentPanel.cpp
            Source/GUI/SaveFolder.cpp
            Source/GUI/AuInstruments.cpp
        Source/GUI/PluginScan.cpp

            Source/GUI/BatchPanel.cpp)

        target_include_directories(ArpventchaMobile PRIVATE Source)
        target_compile_definitions(ArpventchaMobile PUBLIC
            ARPV_MOBILE_DEFAULT=1
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
            JUCE_PLUGINHOST_VST3=1
            JUCE_DISPLAY_SPLASH_SCREEN=0
            JUCE_REPORT_APP_USAGE=0
            JUCE_STANDALONE_FILTER_WINDOW_USE_KIOSK_MODE=0)
        if (APPLE)
            target_sources(ArpventchaMobile PRIVATE Source/Engine/AuV3Format.mm)
        endif()
        target_link_libraries(ArpventchaMobile
            PRIVATE
                shine_mp3
                juce::juce_audio_utils
                juce::juce_audio_processors
                juce::juce_dsp
            PUBLIC
                juce::juce_recommended_config_flags
                juce::juce_recommended_lto_flags)
    endif()
endif()

# ---------------------------------------------------------------- render tool
if (ARPV_BUILD_RENDER_TOOL)
    juce_add_console_app(ArpventchaRender PRODUCT_NAME "ArpventchaRender")
    target_sources(ArpventchaRender PRIVATE ${ARPV_ENGINE_SOURCES} Tools/RenderDemos.cpp)
    target_include_directories(ArpventchaRender PRIVATE Source)
    target_compile_definitions(ArpventchaRender PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(ArpventchaRender
        PRIVATE shine_mp3 juce::juce_audio_formats juce::juce_dsp juce::juce_audio_basics juce::juce_data_structures
        PUBLIC juce::juce_recommended_config_flags)
endif()
