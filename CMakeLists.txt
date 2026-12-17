cmake_minimum_required(VERSION 3.22)

project(Le960
    VERSION 1.0.0
    DESCRIPTION "Eight-step, three-row MIDI sequential controller"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
endif()

option(LE960_BUILD_TESTS "Build the sequencer engine tests" ON)
option(LE960_BUILD_PREVIEW "Build the off-screen interface renderer" OFF)
option(LE960_ENABLE_LV2 "Also build LV2 on Linux" OFF)
set(JUCE_DIR "$ENV{JUCE_DIR}" CACHE PATH "Path to a local JUCE 9 source tree")

if(JUCE_DIR)
    message(STATUS "Using local JUCE from ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(LE960_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND LE960_FORMATS AU)
elseif(UNIX AND LE960_ENABLE_LV2)
    list(APPEND LE960_FORMATS LV2)
endif()

juce_add_binary_data(Le960Assets
    HEADER_NAME Le960Assets.h
    NAMESPACE Le960Assets
    SOURCES
        Assets/onctom_logo.png
        Assets/fonts/BarlowCondensed-Regular.ttf
        Assets/fonts/BarlowCondensed-Medium.ttf
        Assets/fonts/BarlowCondensed-SemiBold.ttf)

set(LE960_SHARED_SOURCES
    Source/Parameters.cpp
    Source/Parameters.h
    Source/SequencerEngine.cpp
    Source/SequencerEngine.h
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/ui/Controls.cpp
    Source/ui/Controls.h
    Source/ui/Le960LookAndFeel.cpp
    Source/ui/Le960LookAndFeel.h)

juce_add_plugin(Le960
    COMPANY_NAME "oncTom"
    BUNDLE_ID "com.onctom.le960"
    PRODUCT_NAME "Le960"
    PLUGIN_NAME "Le960"
    DESCRIPTION "Eight-step, three-row MIDI sequential controller"
    VERSION ${PROJECT_VERSION}
    BUILD_VERSION ${PROJECT_VERSION}
    PLUGIN_MANUFACTURER_CODE Onct
    PLUGIN_CODE L960
    IS_SYNTH FALSE
    IS_MIDI_EFFECT TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES "Fx"
    LV2URI "urn:onctom:le960"
    FORMATS ${LE960_FORMATS}
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Le960 PRIVATE ${LE960_SHARED_SOURCES})
target_include_directories(Le960 PRIVATE Source)
target_compile_definitions(Le960 PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0)
target_link_libraries(Le960
    PRIVATE
        Le960Assets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

if(LE960_BUILD_PREVIEW)
    juce_add_console_app(Le960Preview PRODUCT_NAME "Le960Preview")
    target_sources(Le960Preview PRIVATE Tools/PreviewRender.cpp ${LE960_SHARED_SOURCES})
    target_include_directories(Le960Preview PRIVATE Source)
    target_compile_definitions(Le960Preview PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_REPORT_APP_USAGE=0)
    target_link_libraries(Le960Preview
        PRIVATE Le960Assets juce::juce_audio_utils
        PUBLIC juce::juce_recommended_config_flags)
endif()

if(LE960_BUILD_TESTS)
    juce_add_console_app(Le960Tests PRODUCT_NAME "Le960Tests")
    target_sources(Le960Tests PRIVATE
        Tests/SequencerTests.cpp
        Source/SequencerEngine.cpp
        Source/SequencerEngine.h)
    target_include_directories(Le960Tests PRIVATE Source)
    target_compile_definitions(Le960Tests PRIVATE JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(Le960Tests
        PRIVATE juce::juce_audio_basics
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    enable_testing()
    add_test(NAME Le960SequencerTests COMMAND Le960Tests)
endif()
