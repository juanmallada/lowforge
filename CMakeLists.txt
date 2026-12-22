cmake_minimum_required(VERSION 3.22)
project(LowForge VERSION 2.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(LowForge
    COMPANY_NAME "Mallada"
    PLUGIN_MANUFACTURER_CODE Mall
    PLUGIN_CODE Lwfg
    FORMATS VST3 Standalone
    PRODUCT_NAME "LowForge"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE)

juce_generate_juce_header(LowForge)

juce_add_binary_data(LowForgeAssets SOURCES
    Assets/lowforge-name.png
    Assets/mll-mark.png
    Assets/Acre-Black.ttf)

target_sources(LowForge PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(LowForge PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(LowForge PRIVATE
    LowForgeAssets
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

if (MSVC)
    target_compile_options(LowForge PRIVATE /utf-8)
endif()
