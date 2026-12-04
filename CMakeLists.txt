cmake_minimum_required(VERSION 3.22)
project(ResonanzDrums VERSION 1.4.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(RESONANZ_BUILD_PLUGIN "Build the Windows x64 VST3 instrument" ON)
include(CTest)
add_library(ResonanzDSP STATIC Source/DrumEngine.cpp Source/ChannelStrip.cpp)
target_include_directories(ResonanzDSP PUBLIC Source)
if(MSVC)
    target_compile_options(ResonanzDSP PRIVATE /W4 /permissive-)
else()
    target_compile_options(ResonanzDSP PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(BUILD_TESTING)
    add_executable(ResonanzDSPTests tests/DrumEngineTests.cpp)
    target_link_libraries(ResonanzDSPTests PRIVATE ResonanzDSP)
    add_test(NAME PhysicalModelTests COMMAND ResonanzDSPTests)
    add_executable(ChannelStripTests tests/ChannelStripTests.cpp)
    target_link_libraries(ChannelStripTests PRIVATE ResonanzDSP)
    add_test(NAME ChannelStripTests COMMAND ChannelStripTests)
endif()
if(RESONANZ_BUILD_PLUGIN)
    if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "Resonanz-Drums VST3 supports Windows x64 only. Use -DRESONANZ_BUILD_PLUGIN=OFF for DSP tests elsewhere.")
    endif()
    include(FetchContent)
    # Immutable JUCE 8.0.6 source archive; no local SDK or submodules required.
    FetchContent_Declare(JUCE
        URL https://github.com/juce-framework/JUCE/archive/51a8a6d7aeae7326956d747737ccf1575e61e209.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(JUCE)
    juce_add_plugin(ResonanzDrums
        COMPANY_NAME "Resonanz-Drums"
        BUNDLE_ID "audio.resonanz.drums"
        PLUGIN_MANUFACTURER_CODE Rsna
        PLUGIN_CODE RzDr
        PRODUCT_NAME "Resonanz-Drums"
        DESCRIPTION "Physical modelling percussion instrument"
        VERSION ${PROJECT_VERSION}
        FORMATS VST3
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        VST3_CATEGORIES Instrument Synth
        COPY_PLUGIN_AFTER_BUILD FALSE)
    juce_add_binary_data(ResonanzAssets SOURCES Resources/kit_background.jpg)
    juce_generate_juce_header(ResonanzDrums)
    target_sources(ResonanzDrums PRIVATE
        Source/PluginProcessor.cpp Source/PluginProcessor.h
        Source/PluginEditor.cpp Source/PluginEditor.h)
    target_compile_definitions(ResonanzDrums PUBLIC
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
    target_link_libraries(ResonanzDrums PRIVATE ResonanzDSP ResonanzAssets
        juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
endif()
