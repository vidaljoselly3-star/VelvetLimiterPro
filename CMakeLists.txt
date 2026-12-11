cmake_minimum_required(VERSION 3.22)

project(VelvetLimiterPro VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Runtime estático en Windows: el plugin no necesita el redistribuible de VC++
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# ID único para convivir con el VelvetLimiter original en REAPER:
#   PLUGIN_CODE = VdLp   |   PLUGIN_MANUFACTURER_CODE = Vdal
juce_add_plugin(VelvetLimiterPro
    COMPANY_NAME                "Vidal"
    PLUGIN_MANUFACTURER_CODE    Vdal
    PLUGIN_CODE                 VdLp
    FORMATS                     VST3
    PRODUCT_NAME                "VelvetLimiter Pro"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    VST3_CATEGORIES             Fx Dynamics
    COPY_PLUGIN_AFTER_BUILD     FALSE
)

target_sources(VelvetLimiterPro PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(VelvetLimiterPro PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(VelvetLimiterPro
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
