cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")   # one Mac build for Apple Silicon and Intel
project(PITPUT VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # no extra Windows runtime to install

set(JUCE_PATH "" CACHE PATH "Local JUCE folder. Empty downloads it.")
if(JUCE_PATH)
  add_subdirectory(${JUCE_PATH} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.10 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(PITPUT
  COMPANY_NAME "adam balagan" BUNDLE_ID com.adambalagan.pitput
  PLUGIN_MANUFACTURER_CODE Adba PLUGIN_CODE Pitp
  FORMATS ${FORMATS} PRODUCT_NAME "PITPUT" VERSION 1.0.0
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
  VST3_CATEGORIES Instrument Synth AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD FALSE)

# The voice: machine-made C (see README), kept apart so its warnings and settings don't touch the rest
add_library(voice STATIC Source/voice/pit.c Source/voice/wasm-rt-impl.c Source/voice/wasm-rt-mem-impl.c)
set_target_properties(voice PROPERTIES C_STANDARD 11 C_EXTENSIONS ON POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)
target_include_directories(voice PUBLIC Source/voice)
if(MSVC)
  target_compile_options(voice PRIVATE /W0 /FI${CMAKE_CURRENT_SOURCE_DIR}/Source/voice/config.h)
else()
  target_compile_options(voice PRIVATE -w -O2 -include ${CMAKE_CURRENT_SOURCE_DIR}/Source/voice/config.h)
endif()

juce_add_binary_data(words SOURCES Data/hebrew.bin Data/english.bin)
set_target_properties(words PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(DEFS JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_sources(PITPUT PRIVATE Source/Processor.cpp Source/Editor.cpp Source/Voice.cpp)
target_compile_definitions(PITPUT PUBLIC ${DEFS})
target_link_libraries(PITPUT PRIVATE voice words juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(PIT_TESTS "Build the test program" OFF)
if(PIT_TESTS)
  juce_add_console_app(pittest PRODUCT_NAME pittest)
  target_sources(pittest PRIVATE Tests/test.cpp Source/Processor.cpp Source/Editor.cpp Source/Voice.cpp)
  target_compile_definitions(pittest PRIVATE ${DEFS} JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(pittest PRIVATE voice words juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
  if(MSVC)
    target_link_options(pittest PRIVATE /STACK:16777216)   # the tests keep many plugins on the stack
  endif()
endif()
