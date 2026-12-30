cmake_minimum_required(VERSION 3.22)

# No Visual C++ Redistributable needed on the machine that runs the plugin.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Mac: one file for both processors, Intel (x86_64) and Apple M series (arm64). Has to come before project().
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Processors")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Oldest macOS version")
endif()

project(RMAPANWR88 VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# JUCE is downloaded on the first configure (about 40 MB). To use a copy you already have:
#   cmake -S . -B build -DRMAPANWR88_JUCE_DIR=C:/path/to/JUCE
set(RMAPANWR88_JUCE_DIR "" CACHE PATH "Existing JUCE 8 folder (optional)")

if(RMAPANWR88_JUCE_DIR)
    add_subdirectory("${RMAPANWR88_JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    include(FetchContent)
    FetchContent_Declare(JUCE URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.15.zip)
    FetchContent_MakeAvailable(JUCE)
endif()

# VST3 everywhere, plus AU on the Mac (Logic and GarageBand) and LV2 on Linux.
set(RMAPANWR88_FORMATS VST3)
if(APPLE)
    list(APPEND RMAPANWR88_FORMATS AU)
elseif(UNIX)
    list(APPEND RMAPANWR88_FORMATS LV2)
endif()

juce_add_plugin(RMAPANWR88
    PRODUCT_NAME "RMA PAN-WR88"
    COMPANY_NAME "RMA"
    BUNDLE_ID "com.rma.panwr88"
    PLUGIN_MANUFACTURER_CODE Rmap
    PLUGIN_CODE Pw88
    FORMATS ${RMAPANWR88_FORMATS}
    AU_MAIN_TYPE kAudioUnitType_Effect
    LV2URI "urn:rma:panwr88"   # hosts save this in projects: never change it
    LV2_PLUGIN_CLASS MixerPlugin
    VST3_CATEGORIES Fx EQ "Channel Strip"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

# The panel is rendered in 3D by art/panel.py and art/compose.py
file(GLOB panel_pictures CONFIGURE_DEPENDS Assets/panel/*.jpg Assets/panel/*.png)
juce_add_binary_data(RMAPANWR88Assets SOURCES
    Assets/BarlowSemiCondensed-Medium.ttf
    Assets/BarlowSemiCondensed-SemiBold.ttf
    ${panel_pictures})

target_sources(RMAPANWR88 PRIVATE
    Source/dsp/ChannelStrip.cpp
    Source/Parameters.cpp
    Source/Presets.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/Look.cpp
    Source/ui/Skin.cpp)

target_compile_definitions(RMAPANWR88 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(RMAPANWR88
    PRIVATE
        RMAPANWR88Assets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Linux builds run on older distributions and bring their own C++ runtime.
if(UNIX AND NOT APPLE)
    foreach(format IN LISTS RMAPANWR88_FORMATS)
        target_sources(RMAPANWR88_${format} PRIVATE Source/LinuxCompat.c)
        target_link_options(RMAPANWR88_${format} PRIVATE -static-libstdc++ -static-libgcc)
    endforeach()
    set_source_files_properties(Source/LinuxCompat.c PROPERTIES COMPILE_OPTIONS "-fno-lto;-fno-builtin;-Wno-missing-prototypes")
endif()

# Offline tests of the audio engine: ctest --test-dir build -C Release --output-on-failure
enable_testing()
add_executable(RMAPANWR88Tests Tests/EngineTests.cpp Source/dsp/ChannelStrip.cpp)
add_test(NAME engine COMMAND RMAPANWR88Tests)

# Draws the panel into a PNG, to check how it looks on a system you do not have at hand.
option(RMAPANWR88_PANEL_PICTURE "Build the panel picture tool" OFF)
if(RMAPANWR88_PANEL_PICTURE)
    juce_add_console_app(RMAPANWR88Picture)
    get_target_property(plugin_sources RMAPANWR88 SOURCES)
    list(FILTER plugin_sources INCLUDE REGEX "Source/.*cpp$")
    target_sources(RMAPANWR88Picture PRIVATE Tests/PanelPicture.cpp ${plugin_sources})
    target_compile_definitions(RMAPANWR88Picture PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Name="RMA PAN-WR88" JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(RMAPANWR88Picture PRIVATE
        RMAPANWR88Assets juce::juce_audio_utils
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
