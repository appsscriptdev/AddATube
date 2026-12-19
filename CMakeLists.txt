cmake_minimum_required(VERSION 3.22)

project(AddATube VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "Build architecture")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum macOS version")
endif()

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.18-security
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

set(ADDATUBE_DSP_SOURCES
    Source/DSP/TubeSpec.h
    Source/DSP/TubeDatabase.h
    Source/DSP/TubeDatabase.cpp
    Source/DSP/TubePhysics.h
    Source/DSP/TubePhysics.cpp
    Source/DSP/TransformerModel.h
    Source/DSP/TubeCircuit.h
    Source/DSP/TubeCircuit.cpp
    Source/DSP/AddATubeEngine.h
    Source/DSP/AddATubeEngine.cpp
)

set(ADDATUBE_PLUGIN_SOURCES
    Source/Plugin/Parameters.h
    Source/Plugin/PluginProcessor.h
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.h
    Source/Plugin/PluginEditor.cpp
)

set(ADDATUBE_UI_SOURCES
    Source/UI/TubeVisualSpec.h
    Source/UI/TubeVisualSpec.cpp
    Source/UI/TubeRenderer.h
    Source/UI/TubeRenderer.cpp
    Source/UI/AddATubeLookAndFeel.h
    Source/UI/AddATubeLookAndFeel.cpp
    Source/UI/TransferCurveView.h
    Source/UI/CircuitLabPanel.h
    Source/UI/CircuitLabPanel.cpp
)

juce_add_plugin(AddATube
    COMPANY_NAME "AddATube"
    BUNDLE_ID "com.addatube.AddATube"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE AdTb
    PLUGIN_CODE AdTu
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "AddATube"
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES "Fx" "Distortion"
)

target_sources(AddATube PRIVATE
    ${ADDATUBE_DSP_SOURCES}
    ${ADDATUBE_PLUGIN_SOURCES}
    ${ADDATUBE_UI_SOURCES}
)

target_include_directories(AddATube PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(AddATube PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
)

target_link_libraries(AddATube PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

juce_add_console_app(AddATubeAnalyzer
    PRODUCT_NAME "AddATubeAnalyzer"
)

target_sources(AddATubeAnalyzer PRIVATE
    Source/Analyzer/main.cpp
    ${ADDATUBE_DSP_SOURCES}
    ${ADDATUBE_PLUGIN_SOURCES}
    ${ADDATUBE_UI_SOURCES}
)

target_include_directories(AddATubeAnalyzer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(AddATubeAnalyzer PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_STANDALONE_APPLICATION=1
)

target_link_libraries(AddATubeAnalyzer PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce_recommended_warning_flags
)

add_custom_target(AddATube_Package ALL
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/scripts/package_dmg.sh
            "${CMAKE_BINARY_DIR}/AddATube_artefacts/$<CONFIG>"
            "${CMAKE_CURRENT_SOURCE_DIR}/dist"
    DEPENDS AddATube_AU AddATube_VST3 AddATube_Standalone
    COMMENT "Installing AddATube locally and building dist/AddATube-Installer.dmg"
    VERBATIM
)
