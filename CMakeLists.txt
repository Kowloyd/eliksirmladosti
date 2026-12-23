cmake_minimum_required(VERSION 3.22)
project(LXRX VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
  enable_language(OBJC OBJCXX)
endif()
if(MSVC)
  add_compile_options(/utf-8)
endif()

# JUCE: koristi lokalnu kopiju ako zadas -DJUCE_DIR=putanja, inace je sam preuzima sa GitHub-a
set(JUCE_DIR "" CACHE PATH "Lokalni JUCE folder (opciono)")
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(LXRX_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND LXRX_FORMATS AU)
endif()
option(LXRX_COPY "Instaliraj plugin u sistemski folder poslije builda" OFF)
option(LXRX_MINIMAL_LINUX "Linux build bez ALSA/Xrandr/Xinerama/Xcursor zaglavlja" OFF)

juce_add_plugin(LXRX
  PRODUCT_NAME "LXR-X"
  COMPANY_NAME "LXRX Personal"
  BUNDLE_ID "com.lxrxpersonal.drumlab"
  PLUGIN_MANUFACTURER_CODE Lxpp
  PLUGIN_CODE Lxr1
  FORMATS ${LXRX_FORMATS}
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  VST3_CATEGORIES Instrument Drum Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD ${LXRX_COPY})

target_sources(LXRX PRIVATE
  Source/Params.cpp Source/Factory.cpp Source/Engine.cpp
  Source/Processor.cpp Source/Library.cpp Source/Editor.cpp Source/Widgets.cpp Source/SeqView.cpp)
target_compile_definitions(LXRX PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_REPORT_APP_USAGE=0 JUCE_MODAL_LOOPS_PERMITTED=0)
if(LXRX_MINIMAL_LINUX)
  target_compile_definitions(LXRX PUBLIC JUCE_ALSA=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
endif()
target_link_libraries(LXRX PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_gui_basics
  PUBLIC juce::juce_recommended_config_flags)

# Testovi: cmake -DLXRX_TESTS=ON
option(LXRX_TESTS "Izgradi testove" OFF)
if(LXRX_TESTS)
  add_executable(engine_test Tests/engine_test.cpp Source/Params.cpp Source/Factory.cpp Source/Engine.cpp)
  if(UNIX AND NOT APPLE)      # gui_test koristi X11
    add_executable(gui_test Tests/gui_test.cpp)
    target_link_libraries(gui_test PRIVATE LXRX)
    target_include_directories(gui_test PRIVATE $<TARGET_PROPERTY:LXRX,INCLUDE_DIRECTORIES>)
    target_compile_definitions(gui_test PRIVATE $<TARGET_PROPERTY:LXRX,COMPILE_DEFINITIONS>)
  endif()
  enable_testing()
  add_test(NAME engine COMMAND engine_test)
endif()
