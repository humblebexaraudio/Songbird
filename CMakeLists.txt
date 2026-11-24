cmake_minimum_required(VERSION 3.22)

# Songbird — vocal polish by Humble Bexar Audio
# AU / VST3 / Standalone on macOS, VST3 / Standalone on Windows, AUv3 + app on iOS.

option(SONGBIRD_TESTS_ONLY "Only build the DSP tests (no JUCE download)" OFF)

if(APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Oldest macOS supported (lowest the current Xcode allows)")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum iOS version")
endif()

project(Songbird VERSION 1.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(SONGBIRD_TESTS_ONLY)
    add_executable(songbird_tests tests/core_test.cpp)
    if(NOT MSVC)
        target_compile_options(songbird_tests PRIVATE -O2 -Wall -Wextra)
    endif()
    return()
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(BUNDLE_ID "com.humblebexaraudio.songbird")

if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(DEFAULT_FORMATS "AUv3;Standalone")
elseif(APPLE)
    set(DEFAULT_FORMATS "AU;VST3;Standalone")
else()
    set(DEFAULT_FORMATS "VST3;Standalone")
endif()
set(SONGBIRD_FORMATS "${DEFAULT_FORMATS}" CACHE STRING "Plug-in formats to build")

juce_add_plugin(Songbird
    COMPANY_NAME "Humble Bexar Audio"
    COMPANY_WEBSITE "https://humblebexaraudio.com"
    BUNDLE_ID ${BUNDLE_ID}
    PLUGIN_MANUFACTURER_CODE Hmbx
    PLUGIN_CODE Sgbd
    FORMATS ${SONGBIRD_FORMATS}
    PRODUCT_NAME "Songbird"
    DESCRIPTION "Vocal polish: pitch correction, vibrato, tone and space"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Vocals "Pitch Shift"
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Songbird uses the microphone so you can hear your voice through it in the standalone app."
    IPHONE_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    IPAD_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
    REQUIRES_FULL_SCREEN FALSE
    STATUS_BAR_HIDDEN TRUE)

target_sources(Songbird PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Songbird PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

# Humble Bexar bear head logo for the faceplate label (Source/BexarLogo.h)
juce_add_binary_data(SongbirdBexarLogoData HEADER_NAME BexarLogoData.h NAMESPACE BexarLogoData SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head.png
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head-cream.png)
set_target_properties(SongbirdBexarLogoData PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(Songbird PRIVATE SongbirdBexarLogoData)

target_link_libraries(Songbird
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
