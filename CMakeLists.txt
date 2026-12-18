cmake_minimum_required(VERSION 3.22)

project(KronosonTune VERSION 0.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Descarga JUCE automáticamente al compilar
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG master
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

# Descarga Signalsmith Linear (dependencia FFT/STFT de Signalsmith Stretch, licencia MIT)
FetchContent_Declare(
    signalsmith_linear
    GIT_REPOSITORY https://github.com/Signalsmith-Audio/linear.git
    GIT_TAG main
    GIT_SHALLOW TRUE
    GIT_SUBMODULES ""
    SOURCE_DIR "${CMAKE_BINARY_DIR}/third_party/signalsmith-linear"
    SOURCE_SUBDIR "_no_cmake_subdir"
)
FetchContent_MakeAvailable(signalsmith_linear)

# Descarga Signalsmith Stretch (motor espectral con bloqueo de fase y formantes, licencia MIT)
FetchContent_Declare(
    signalsmith_stretch
    GIT_REPOSITORY https://github.com/Signalsmith-Audio/signalsmith-stretch.git
    GIT_TAG main
    GIT_SHALLOW TRUE
    GIT_SUBMODULES ""
    SOURCE_DIR "${CMAKE_BINARY_DIR}/third_party/signalsmith-stretch"
    SOURCE_SUBDIR "_no_cmake_subdir"
)
FetchContent_MakeAvailable(signalsmith_stretch)

juce_add_plugin(KronosonTune
    COMPANY_NAME "Kronoson"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Krns
    PLUGIN_CODE Kt01
    FORMATS VST3 Standalone
    PRODUCT_NAME "Kronoson-Tune"
)

target_sources(KronosonTune
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

target_include_directories(KronosonTune
    SYSTEM PRIVATE
        "${CMAKE_BINARY_DIR}/third_party"
        "${CMAKE_BINARY_DIR}/third_party/signalsmith-stretch"
        "${CMAKE_BINARY_DIR}/third_party/signalsmith-linear"
)

if(MSVC)
    target_compile_options(KronosonTune PRIVATE /utf-8)
    target_compile_definitions(KronosonTune PRIVATE _USE_MATH_DEFINES NOMINMAX)
endif()

target_compile_definitions(KronosonTune
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(KronosonTune
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
