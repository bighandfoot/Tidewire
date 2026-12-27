cmake_minimum_required(VERSION 3.22)
project(Tidewire VERSION 1.0.1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
# JUCE 8.0.9 is downloaded unless JUCE_DIR points at a local copy of it.
set(JUCE_DIR "" CACHE PATH "Local JUCE 8.0.9 checkout (optional)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

file(GLOB TW_DSP CONFIGURE_DEPENDS Source/*.cpp Source/dsp/*.cpp)
list(FILTER TW_DSP EXCLUDE REGEX "PluginProcessor\\.cpp$")
file(GLOB TW_CHECKS CONFIGURE_DEPENDS Tests/Check*.cpp)
file(GLOB TW_UI CONFIGURE_DEPENDS Source/ui/*.cpp)

set(TW_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 _USE_MATH_DEFINES=1 NOMINMAX=1 TW_VERSION="${PROJECT_VERSION}")

juce_add_plugin(Tidewire
    COMPANY_NAME "Tidewire" PLUGIN_MANUFACTURER_CODE Tdwr PLUGIN_CODE TwS1
    FORMATS VST3 Standalone PRODUCT_NAME "Tidewire"
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Instrument Synth COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(Tidewire PRIVATE ${TW_DSP} ${TW_UI} Source/PluginProcessor.cpp)
target_include_directories(Tidewire PRIVATE Source)
target_compile_definitions(Tidewire PUBLIC ${TW_DEFS})
target_link_libraries(Tidewire PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# DSP-only checks: no processor, no UI, quick to build.
juce_add_console_app(TidewireTests PRODUCT_NAME "TidewireTests")
target_sources(TidewireTests PRIVATE ${TW_DSP} Tests/TestMain.cpp ${TW_CHECKS})
target_include_directories(TidewireTests PRIVATE Source)
target_compile_definitions(TidewireTests PRIVATE ${TW_DEFS})
target_link_libraries(TidewireTests PRIVATE juce::juce_audio_basics juce::juce_audio_formats juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Whole plugin without a host: state round trip, and the editor rendered to PNG.
juce_add_console_app(TidewireShot PRODUCT_NAME "TidewireShot")
target_sources(TidewireShot PRIVATE ${TW_DSP} ${TW_UI} Source/PluginProcessor.cpp Tests/ShotMain.cpp)
target_include_directories(TidewireShot PRIVATE Source)
target_compile_definitions(TidewireShot PRIVATE ${TW_DEFS} JucePlugin_Name="Tidewire" JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(TidewireShot PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Loads the built .vst3 through a real VST3 host, and runs every preset through the processor.
juce_add_console_app(TidewireHost PRODUCT_NAME "TidewireHost")
target_sources(TidewireHost PRIVATE ${TW_DSP} ${TW_UI} Source/PluginProcessor.cpp Tests/HostMain.cpp)
target_include_directories(TidewireHost PRIVATE Source)
target_compile_definitions(TidewireHost PRIVATE ${TW_DEFS} JucePlugin_Name="Tidewire" JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_PLUGINHOST_VST3=1)
target_link_libraries(TidewireHost PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
