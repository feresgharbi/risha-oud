cmake_minimum_required(VERSION 3.22)
project(RishaOud VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()
if(MSVC)
    # static runtime: the plugin works on any Windows PC without installing VC++ redistributables
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Use a local JUCE checkout with -DJUCE_DIR=/path/to/JUCE, otherwise download it.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(RISHA_FORMATS VST3 AU Standalone)
elseif(WIN32)
    set(RISHA_FORMATS VST3 Standalone)
else()
    set(RISHA_FORMATS VST3)
endif()

juce_add_plugin(RishaOud
    COMPANY_NAME "Risha Audio"
    BUNDLE_ID "com.risha-audio.risha-oud"
    PLUGIN_MANUFACTURER_CODE Rsha
    PLUGIN_CODE Roud
    FORMATS ${RISHA_FORMATS}
    PRODUCT_NAME "Risha Oud"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(RishaOud PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(RishaOud PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(UNIX AND NOT APPLE)
    # lets the plugin build on minimal Linux machines (headless CI / test boxes)
    target_compile_definitions(RishaOud PUBLIC
        JUCE_ALSA=0 JUCE_JACK=0
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
endif()

target_link_libraries(RishaOud
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Optional: a test host that loads the built VST3 and checks it (cmake -DRISHA_HOST_TEST=ON)
option(RISHA_HOST_TEST "Build the plugin host test" OFF)
if(RISHA_HOST_TEST)
    juce_add_console_app(RishaHostTest PRODUCT_NAME "RishaHostTest")
    target_sources(RishaHostTest PRIVATE tests/PluginHostTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(RishaHostTest PRIVATE
        "JucePlugin_Name=\"Risha Oud\"" JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
    target_link_libraries(RishaHostTest PRIVATE juce::juce_audio_utils juce::juce_audio_formats
        PUBLIC juce::juce_recommended_config_flags)
endif()
