cmake_minimum_required(VERSION 3.22)

project(ChordDisplay VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE 位置（相对于本文件）
# JUCE 位置：优先用环境变量 JUCE_DIR，其次同级目录 ../JUCE，最后退回到本地开发路径
if (NOT DEFINED JUCE_DIR)
    if (DEFINED ENV{JUCE_DIR})
        set(JUCE_DIR "$ENV{JUCE_DIR}")
    elseif (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE/CMakeLists.txt")
        set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE")
    elseif (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE-8.0.4/CMakeLists.txt")
        set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE-8.0.4")
    else()
        message(FATAL_ERROR
            "找不到 JUCE。请设置环境变量 JUCE_DIR 指向 JUCE 源码根目录，"
            "或把 JUCE 放在本工程同级目录（../JUCE）。")
    endif()
endif()

if(NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "找不到 JUCE: ${JUCE_DIR}")
endif()

add_subdirectory("${JUCE_DIR}" JUCE)

juce_add_plugin(ChordDisplay
    COMPANY_NAME "Luvsic"
    PLUGIN_MANUFACTURER_CODE Lvs c
    PLUGIN_CODE Chrd
    FORMATS VST3
    IS_MIDI_EFFECT FALSE
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    NEEDS_CURL FALSE
    NEEDS_WEB_BROWSER FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
)

juce_generate_juce_header(ChordDisplay)

target_sources(ChordDisplay PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_options(ChordDisplay PRIVATE /utf-8 /MP)

target_compile_definitions(ChordDisplay PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
)

target_link_libraries(ChordDisplay PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
