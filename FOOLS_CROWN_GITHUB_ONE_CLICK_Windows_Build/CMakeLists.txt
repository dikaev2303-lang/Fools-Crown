cmake_minimum_required(VERSION 3.22)
project(FoolsCrown VERSION 0.1.0)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(FoolsCrown
    COMPANY_NAME "Fools Crown Audio"
    BUNDLE_ID "audio.foolscrown.thefoolamp"
    PLUGIN_MANUFACTURER_CODE FCrn
    PLUGIN_CODE F001
    FORMATS VST3 Standalone
    PRODUCT_NAME "FOOL'S CROWN - THE FOOL AMP"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(FoolsCrown)

target_sources(FoolsCrown PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_features(FoolsCrown PRIVATE cxx_std_17)
target_compile_definitions(FoolsCrown PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(FoolsCrown PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
