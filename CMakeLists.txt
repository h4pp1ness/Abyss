cmake_minimum_required(VERSION 3.22)
project(ABYSS VERSION 0.1.0)

# Set JUCE_DIR to your JUCE checkout, or add JUCE as a git submodule in this folder.
if(NOT DEFINED JUCE_DIR)
    message(FATAL_ERROR "Set JUCE_DIR to the folder containing JUCEConfig.cmake (JUCE 7 or 8).")
endif()
add_subdirectory("${JUCE_DIR}" JUCE)

juce_add_plugin(ABYSS
    COMPANY_NAME "Abyss Audio"
    BUNDLE_ID "audio.abyss.extremesoundengine"
    PLUGIN_MANUFACTURER_CODE Abys
    PLUGIN_CODE Aby1
    FORMATS VST3 Standalone
    PRODUCT_NAME "ABYSS"
    DESCRIPTION "Atmospheric extreme-metal synthesizer"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(ABYSS)

target_sources(ABYSS PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_features(ABYSS PRIVATE cxx_std_17)
target_compile_definitions(ABYSS PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(ABYSS PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags
)
