cmake_minimum_required(VERSION 3.22)
project(Rompler VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)

include(FetchContent)

FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.18-security
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

set(BUILD_JUCE_PLUGIN OFF CACHE BOOL "" FORCE)
set(BUILD_RACK_PLUGIN OFF CACHE BOOL "" FORCE)
FetchContent_Declare(airwin2rack
  GIT_REPOSITORY https://github.com/baconpaul/airwin2rack.git
  GIT_TAG main
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(airwin2rack)

juce_add_plugin(Rompler
  COMPANY_NAME "Rompler"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Rmpl
  PLUGIN_CODE Rmp1
  FORMATS VST3 AU
  PRODUCT_NAME "Rompler"
)

target_sources(Rompler PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp
  Source/AirwinHost.cpp
)

target_include_directories(Rompler PRIVATE Source)

target_compile_definitions(Rompler PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Rompler PRIVATE
  juce::juce_audio_utils
  juce::juce_audio_processors
  juce::juce_dsp
  airwin-registry
)
