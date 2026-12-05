cmake_minimum_required(VERSION 3.22)

# Static MSVC runtime so users don't need the VC++ redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(NRGdonk VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.8
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# Web UI files -> BinaryData.h (index_html, style_css, app_js, index_js, check_native_interop_js)
juce_add_binary_data(NRGdonkData SOURCES
    src/web/index.html
    src/web/style.css
    src/web/app.js
    src/web/js/juce/index.js
    src/web/js/juce/check_native_interop.js)

juce_add_plugin(NRGdonk
    COMPANY_NAME                "Aron H"
    PRODUCT_NAME                "NRGdonk"
    PLUGIN_MANUFACTURER_CODE    Arnh
    PLUGIN_CODE                 Ndnk
    FORMATS                     VST3 Standalone
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    NEEDS_WEBVIEW2              TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Instrument Synth)

target_sources(NRGdonk PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/DonkSynth.cpp)

target_include_directories(NRGdonk PRIVATE src)

target_compile_definitions(NRGdonk PUBLIC
    JUCE_WEB_BROWSER=1
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1)

target_link_libraries(NRGdonk
    PRIVATE
        NRGdonkData
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
