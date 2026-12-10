cmake_minimum_required(VERSION 3.22)
project(MeloWavePump VERSION 1.0.1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# French UI strings are UTF-8 literals (sources are UTF-8 without BOM) decoded
# with juce::String::fromUTF8. Make MSVC read sources and emit literals as
# UTF-8 too, instead of the system codepage, so the bytes reaching fromUTF8
# are correct on every machine.
if(MSVC)
    add_compile_options(/utf-8)
else()
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libs/JUCE/CMakeLists.txt")
    add_subdirectory(libs/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(MeloWavePump
    COMPANY_NAME "MeloWave Studio"
    COMPANY_WEBSITE "https://melowawestudio.netlify.app"
    BUNDLE_ID "com.melowavestudio.melowavepump"
    PLUGIN_MANUFACTURER_CODE Mlwv
    PLUGIN_CODE MlPm
    FORMATS VST3 Standalone AU
    PRODUCT_NAME "MeloWave Pump"
    DESCRIPTION "Tempo-synced sidechain ducking effect with editable pump curves, multiband mode and MIDI/sidechain triggering"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Fx" "Dynamics"
    AU_MAIN_TYPE "kAudioUnitType_Effect")

target_sources(MeloWavePump PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/LicenseManager.cpp)
target_include_directories(MeloWavePump PRIVATE Source)
# Licence verification is fully offline (Ed25519 signatures): no network, no curl.
target_compile_definitions(MeloWavePump PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(MeloWavePump PRIVATE juce::juce_audio_utils juce::juce_data_structures juce::juce_audio_formats juce::juce_audio_processors juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

option(MELOWAVE_PUMP_BUILD_TESTS "Build standalone DSP tests, licence tests and demo renderer" ON)
if(MELOWAVE_PUMP_BUILD_TESTS)
    add_executable(engine_test tests/engine_test.cpp)
    target_include_directories(engine_test PRIVATE Source)
    add_executable(offline_render tools/offline_render.cpp)
    target_include_directories(offline_render PRIVATE Source)

    juce_add_console_app(LicenseTest PRODUCT_NAME "MeloWave Pump License Test")
    target_sources(LicenseTest PRIVATE tests/license_test.cpp)
    target_include_directories(LicenseTest PRIVATE Source)
    target_compile_definitions(LicenseTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(LicenseTest PRIVATE juce::juce_core
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    juce_generate_juce_header(LicenseTest)
endif()
