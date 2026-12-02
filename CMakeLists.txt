cmake_minimum_required (VERSION 3.22)

set (CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
# static runtime: the plug-in runs without the Visual C++ redistributable
set (CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project (AlphaXLim VERSION 1.0.0 LANGUAGES C CXX)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_POSITION_INDEPENDENT_CODE ON)

if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set (CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif ()

option (XLIM_BUILD_TESTS "Build the engine test program" ON)
option (XLIM_BUILD_SNAPSHOT "Build the editor screenshot / paint benchmark tool (developers)" OFF)
option (XLIM_HEADLESS_LINUX "Linux developer build without ALSA / X extensions" OFF)
set (XLIM_JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (otherwise JUCE is downloaded)")
if (APPLE)
    set (XLIM_FORMATS "VST3;AU" CACHE STRING "Plug-in formats to build")
else ()
    set (XLIM_FORMATS "VST3" CACHE STRING "Plug-in formats to build")
endif ()

# ---------------------------------------------------------------------------- JUCE 8
if (XLIM_JUCE_DIR)
    add_subdirectory ("${XLIM_JUCE_DIR}" JUCE EXCLUDE_FROM_ALL)
else ()
    include (FetchContent)
    FetchContent_Declare (JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.9
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable (JUCE)
endif ()

# ---------------------------------------------------------------------------- DSP engine (framework free)
add_library (xlim_engine STATIC Source/dsp/MaximizerEngine.cpp)
target_include_directories (xlim_engine PUBLIC Source/dsp)
if (MSVC)
    target_compile_options (xlim_engine PRIVATE /O2 /fp:fast)
else ()
    target_compile_options (xlim_engine PRIVATE -O3 -fno-math-errno)
endif ()

# ---------------------------------------------------------------------------- plug-in
juce_add_plugin (AlphaXLim
    COMPANY_NAME "Alpha Audio"
    COMPANY_WEBSITE "https://github.com/djfabiobachata/Alpha-XLim"
    BUNDLE_ID com.alphaaudio.xlim
    PRODUCT_NAME "Alpha XLim"
    VERSION ${PROJECT_VERSION}
    PLUGIN_MANUFACTURER_CODE Alfa
    PLUGIN_CODE XLim
    FORMATS ${XLIM_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Dynamics Mastering
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data (XLimAssets
    HEADER_NAME XLimAssets.h
    NAMESPACE XLimAssets
    SOURCES
        assets/fonts/Michroma-Regular.ttf
        assets/fonts/BarlowCondensed-Bold.ttf
        assets/fonts/BarlowCondensed-SemiBold.ttf
        assets/fonts/ShareTechMono-Regular.ttf)

target_sources (AlphaXLim PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/XLimLookAndFeel.cpp
    Source/ui/Widgets.cpp)

target_include_directories (AlphaXLim PRIVATE Source)

target_compile_definitions (AlphaXLim PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_SILENCE_XCODE_15_LINKER_WARNING=1)

if (XLIM_HEADLESS_LINUX)
    target_compile_definitions (AlphaXLim PUBLIC JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0
        JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=0)
endif ()

target_link_libraries (AlphaXLim
    PRIVATE
        XLimAssets
        xlim_engine
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------- tests
if (XLIM_BUILD_TESTS)
    add_executable (xlim_engine_tests tests/EngineTests.cpp)
    target_link_libraries (xlim_engine_tests PRIVATE xlim_engine)
endif ()

# ---------------------------------------------------------------------------- developer tool
if (XLIM_BUILD_SNAPSHOT)
    juce_add_gui_app (xlim_snapshot PRODUCT_NAME "xlim_snapshot")
    target_sources (xlim_snapshot PRIVATE tools/Snapshot.cpp)
    target_include_directories (xlim_snapshot PRIVATE Source)
    target_link_libraries (xlim_snapshot PRIVATE AlphaXLim juce::juce_audio_processors juce::juce_gui_basics)
endif ()
