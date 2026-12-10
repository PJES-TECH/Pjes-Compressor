cmake_minimum_required(VERSION 3.22)
project(PJES_COMP_1217 VERSION 1.0.0 LANGUAGES CXX)

if(NOT WIN32 AND NOT CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    message(FATAL_ERROR "PJES COMP 1217 supports macOS (VST3/AU) and Windows (VST3) only.")
endif()
if(WIN32 AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "PJES COMP 1217 requires a 64-bit Windows toolchain.")
endif()
if(WIN32 AND CMAKE_GENERATOR_PLATFORM AND NOT CMAKE_GENERATOR_PLATFORM STREQUAL "x64")
    message(FATAL_ERROR "PJES COMP 1217 supports Windows x64 only.")
endif()
if(WIN32 AND CMAKE_SYSTEM_PROCESSOR AND NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|x86_64|x64)$")
    message(FATAL_ERROR "PJES COMP 1217 supports Windows x64 only.")
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

set(PLUGIN_FORMATS VST3)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
endif()

juce_add_plugin(PJES_COMP_1217
    COMPANY_NAME "PJES TECH"
    BUNDLE_ID "com.pjestech.comp1217"
    PLUGIN_MANUFACTURER_CODE PJES
    PLUGIN_CODE C121
    PRODUCT_NAME "PJES COMP 1217"
    DESCRIPTION "Stereo VCA compressor"
    FORMATS ${PLUGIN_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect)

juce_generate_juce_header(PJES_COMP_1217)

target_sources(PJES_COMP_1217 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/LookAndFeel.cpp
    Source/LookAndFeel.h
    Source/PresetManager.cpp
    Source/PresetManager.h)

target_compile_features(PJES_COMP_1217 PRIVATE cxx_std_17)
target_compile_definitions(PJES_COMP_1217 PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(PJES_COMP_1217 PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)

if(APPLE)
    set_target_properties(PJES_COMP_1217 PROPERTIES
        OSX_ARCHITECTURES "arm64;x86_64"
        OSX_DEPLOYMENT_TARGET "10.13")
endif()
