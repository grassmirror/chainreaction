cmake_minimum_required(VERSION 3.22)

project(ChainReaction VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Prefer a local JUCE checkout; otherwise fetch.
if(EXISTS "${CMAKE_SOURCE_DIR}/libs/JUCE/CMakeLists.txt")
    add_subdirectory(libs/JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(
        juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
    )
    FetchContent_MakeAvailable(juce)
endif()

juce_add_plugin(ChainReaction
    COMPANY_NAME "Kirk"
    BUNDLE_ID "com.kirk.chainreaction"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE KrkJ
    PLUGIN_CODE ChRx
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "Chain Reaction"
    VST3_CATEGORIES Instrument Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
)

juce_generate_juce_header(ChainReaction)

target_sources(ChainReaction
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/ChainEngine.cpp
        Source/DrumSynth.cpp
        Source/PatchGraphComponent.cpp
        Source/Presets.cpp
)

target_compile_definitions(ChainReaction
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(ChainReaction
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
