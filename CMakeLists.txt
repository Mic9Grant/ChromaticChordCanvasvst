# © 2026 Danvion Michael Grant — all rights reserved
# Michael⁹ Grant's Chromatic Chord Canvas — FL Studio instrument plugin (VST3 / AU / Standalone)
cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")

project(ChromaticChordCanvas VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_HOST_TEST "Build the unit test and host test executables" OFF)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

set(CCC_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND CCC_FORMATS AU)
endif()

juce_add_plugin(ChromaticChordCanvas
    COMPANY_NAME "Danvion Michael Grant"
    COMPANY_COPYRIGHT "Copyright (c) 2026 Danvion Michael Grant - all rights reserved"
    BUNDLE_ID com.dmgrant.chromaticchordcanvas
    PLUGIN_MANUFACTURER_CODE Dmgr
    PLUGIN_CODE Ccnv
    FORMATS ${CCC_FORMATS}
    PRODUCT_NAME "Chromatic Chord Canvas"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

juce_add_binary_data(ChromaticChordCanvasAssets SOURCES
    Assets/background.jpg
    Assets/background_base.jpg
    Assets/head.png
    Assets/brush.png)

target_sources(ChromaticChordCanvas PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(ChromaticChordCanvas PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(MSVC)
    target_compile_options(ChromaticChordCanvas PRIVATE /utf-8)
endif()

target_link_libraries(ChromaticChordCanvas
    PRIVATE
        ChromaticChordCanvasAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(BUILD_HOST_TEST)
    # Plain unit test for the theory core and engine (no JUCE).
    add_executable(CCCEngineTests Tests/EngineTests.cpp)
    target_include_directories(CCCEngineTests PRIVATE Source)

    # Host test: compiles the real processor and editor and drives them like a DAW would.
    juce_add_console_app(CCCHostTest PRODUCT_NAME "CCC Host Test")
    target_sources(CCCHostTest PRIVATE
        Tests/HostTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_include_directories(CCCHostTest PRIVATE Source)
    target_compile_definitions(CCCHostTest PRIVATE
        JucePlugin_Name="Chromatic Chord Canvas"
        JUCE_STANDALONE_APPLICATION=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)
    target_link_libraries(CCCHostTest PRIVATE
        ChromaticChordCanvasAssets
        juce::juce_audio_utils
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
endif()
