cmake_minimum_required(VERSION 3.22)
project(EtherealVST VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

if(DEFINED ENV{CI})
    set(ETH_COPY FALSE)
else()
    set(ETH_COPY TRUE)
endif()

juce_add_plugin(Ethereal
    COMPANY_NAME "EtherealAudio"
    PLUGIN_MANUFACTURER_CODE Ethr
    PLUGIN_CODE Eth1
    FORMATS VST3 Standalone
    PRODUCT_NAME "Ethereal"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD ${ETH_COPY}
    VST3_CATEGORIES Instrument Synth)

target_sources(Ethereal PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Ethereal PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Ethereal
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
