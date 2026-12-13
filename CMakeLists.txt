cmake_minimum_required(VERSION 3.22)

# Match Grass Lab: do not force a universal binary by default.
# Native arch (arm64 on Mac Studio) avoids CLT linker/SDK mismatches that
# show up as "tapi error: malformed file" / "unknown architecture arm64e.x1"
# when building arm64;x86_64 against a newer MacOSX SDK.
# Override with: cmake -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" ...
if(APPLE AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

project(ChainReaction VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Same layout as Grass Lab: JUCE lives in libs/JUCE (git submodule).
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/libs/JUCE/CMakeLists.txt")
    message(FATAL_ERROR
        "libs/JUCE is missing. Run:\n"
        "  git submodule update --init --recursive\n"
        "or:\n"
        "  git clone --depth 1 --branch 8.0.6 https://github.com/juce-framework/JUCE.git libs/JUCE")
endif()

add_subdirectory(libs/JUCE EXCLUDE_FROM_ALL)

# Match Grass Lab: VST3 + Standalone (Ableton-ready). AU optional on macOS.
set(_cr_formats VST3 Standalone)
if(APPLE)
    list(APPEND _cr_formats AU)
endif()

juce_add_plugin(ChainReaction
    VERSION 0.1.0
    COMPANY_NAME "Kirk"
    BUNDLE_ID com.kirk.chainreaction
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE KrkJ
    PLUGIN_CODE ChRx
    FORMATS ${_cr_formats}
    PRODUCT_NAME "Refractor"
    VST3_CATEGORIES Instrument Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
)

# JetBrains Mono (SIL Open Font License, see Resources/Fonts/OFL.txt) is embedded for the whole UI.
juce_add_binary_data(ChainReactionFonts
    SOURCES
        Resources/Fonts/JetBrainsMono-Regular.ttf
        Resources/Fonts/JetBrainsMono-Bold.ttf
)

target_sources(ChainReaction
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/ChainEngine.cpp
        Source/DrumSynth.cpp
        Source/PatchGraphComponent.cpp
        Source/Presets.cpp
        Source/Palettes.cpp
        Source/Patterns.cpp
        Source/LockEditor.cpp
        Source/SequencerComponent.cpp
        Source/ModMatrixComponent.cpp
        Source/SampleWaveform.cpp
        Source/ToneShapeView.cpp
        Source/MixerComponent.cpp
)

target_include_directories(ChainReaction
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(ChainReaction
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(ChainReaction
    PRIVATE
        ChainReactionFonts
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

juce_generate_juce_header(ChainReaction)

# Offline audio smoke test: cmake -DCHAIN_REACTION_TESTS=ON, then build ChainReactionRenderTest.
option(CHAIN_REACTION_TESTS "Build the offline render test" OFF)
if(CHAIN_REACTION_TESTS)
    juce_add_console_app(ChainReactionRenderTest PRODUCT_NAME "ChainReactionRenderTest")
    target_sources(ChainReactionRenderTest
        PRIVATE
            tests/RenderTest.cpp
            Source/ChainEngine.cpp
            Source/DrumSynth.cpp
            Source/Presets.cpp
    )
    target_include_directories(ChainReactionRenderTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source)
    target_compile_definitions(ChainReactionRenderTest
        PRIVATE
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
    )
    target_link_libraries(ChainReactionRenderTest
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
    )
    juce_generate_juce_header(ChainReactionRenderTest)
endif()
