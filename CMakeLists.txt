cmake_minimum_required(VERSION 3.22)

# En Mac: binario universal (Apple Silicon + Intel)
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
endif()

project(VOXFX21 VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: usa una copia local (-DJUCE_DIR=...) o la descarga sola
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(VOXFX_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND VOXFX_FORMATS AU)
endif()

juce_add_plugin(VOXFX21
    COMPANY_NAME "21 Academy"
    BUNDLE_ID com.franco.voxfx21
    PLUGIN_MANUFACTURER_CODE F21A
    PLUGIN_CODE Vx21
    FORMATS ${VOXFX_FORMATS}
    PRODUCT_NAME "VOX STAGE"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(VOXFX21 PRIVATE
    Source/Effects.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(VOXFX21 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(VOXFX21
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)

# Prueba offline de los efectos (opcional): -DVOXFX_TESTS=ON
option(VOXFX_TESTS "Compilar la prueba de render" OFF)
if(VOXFX_TESTS)
    juce_add_console_app(VoxFXRenderTest PRODUCT_NAME "VoxFXRenderTest")
    target_sources(VoxFXRenderTest PRIVATE Tests/RenderTest.cpp Source/Effects.cpp)
    target_compile_definitions(VoxFXRenderTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(VoxFXRenderTest PRIVATE juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()
