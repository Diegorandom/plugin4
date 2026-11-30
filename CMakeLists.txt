cmake_minimum_required(VERSION 3.22)
project(Plugin4 VERSION 1.0.0 LANGUAGES C CXX)

set(JUCE_DIR "" CACHE PATH "Root of the JUCE tree")
if (NOT JUCE_DIR)
    foreach(candidato /Applications/JUCE "/Applications/JUCE-8.0.16-security"
                      "$ENV{USERPROFILE}/JUCE" "$ENV{HOME}/JUCE" "C:/JUCE")
        if (EXISTS "${candidato}/CMakeLists.txt")
            set(JUCE_DIR "${candidato}")
            break()
        endif()
    endforeach()
endif()
if (NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found. Pass -DJUCE_DIR=/path/to/JUCE")
endif()

set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "" FORCE)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

add_subdirectory("${JUCE_DIR}" JUCE)

juce_add_plugin(Plugin4
    COMPANY_NAME "Casa Occidente"
    BUNDLE_ID "mx.tec.plugin4"
    PLUGIN_MANUFACTURER_CODE Tecd
    PLUGIN_CODE Plg4
    FORMATS AU VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(Plugin4 PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
    PluginProcessor.h
    PluginEditor.h
    RighteousLookAndFeel.h)

target_compile_definitions(Plugin4 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Plugin4,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Plugin4,JUCE_VERSION>")

target_link_libraries(Plugin4 PRIVATE
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

# El mismo procesador, sin el envoltorio del plugin: imprime lo que sale del
# mid/side con valores conocidos. Comprueba parametro, suavizado y DSP a la vez.
juce_add_console_app(CheckPlugin4 PRODUCT_NAME "Check Plugin4")

target_sources(CheckPlugin4 PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
    PluginProcessor.h
    PluginEditor.h
    RighteousLookAndFeel.h
    check.cpp)

target_compile_definitions(CheckPlugin4 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)

target_link_libraries(CheckPlugin4 PRIVATE
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

# La suite de la Practica 4. Comprueba cada mejora contra una medida y sale con
# codigo 1 si la obligatoria no pasa o si no hay ninguna electiva.
juce_add_console_app(TestsPlugin4 PRODUCT_NAME "Tests Plugin4")

target_sources(TestsPlugin4 PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
    PluginProcessor.h
    PluginEditor.h
    RighteousLookAndFeel.h
    tests.cpp)

target_compile_definitions(TestsPlugin4 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)

target_link_libraries(TestsPlugin4 PRIVATE
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
