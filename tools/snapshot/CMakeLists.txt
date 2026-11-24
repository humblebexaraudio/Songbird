# Renders the faceplate in every finish to PNG files (docs/images), using the real editor code.
# cmake -B build-snap -S tools/snapshot -DJUCE_DIR=/path/to/JUCE && cmake --build build-snap
cmake_minimum_required(VERSION 3.22)
project(SongbirdSnapshot VERSION 1.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()
juce_add_console_app(songbird_snapshot PRODUCT_NAME "songbird_snapshot")
juce_add_binary_data(SongbirdBexarLogoData HEADER_NAME BexarLogoData.h NAMESPACE BexarLogoData SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Resources/logo/humble-bexar-bear-head.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Resources/logo/humble-bexar-bear-head-cream.png)
target_link_libraries(songbird_snapshot PRIVATE SongbirdBexarLogoData)
target_sources(songbird_snapshot PRIVATE
    snapshot.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/PluginProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/PluginEditor.cpp)
target_include_directories(songbird_snapshot PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../Source)
target_compile_definitions(songbird_snapshot PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0
    JucePlugin_Name="Songbird" JucePlugin_Build_Standalone=0)
target_link_libraries(songbird_snapshot PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
