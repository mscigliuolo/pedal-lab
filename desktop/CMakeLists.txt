cmake_minimum_required(VERSION 3.25)
project(PedalLabDesktop VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
if(MSVC)
  add_compile_options(/utf-8) # sorgenti UTF-8: testi italiani con accenti
endif()

include(cmake/Dependencies.cmake)

# ---- ASIO (opzionale: richiede lo Steinberg ASIO SDK in third_party/asiosdk) ----
set(ASIO_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/asiosdk")
if(EXISTS "${ASIO_SDK_DIR}/common/iasiodrv.h")
  option(PEDALLAB_ASIO "Abilita ASIO" ON)
else()
  option(PEDALLAB_ASIO "Abilita ASIO" OFF)
endif()

# ---- Core DSP + preset, senza UI ----
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS src/dsp/*.cpp src/preset/*.cpp)
add_library(pedallab_core STATIC ${CORE_SOURCES} src/core_placeholder.cpp)
target_include_directories(pedallab_core PUBLIC src)
target_link_libraries(pedallab_core
  # WHOLE_ARCHIVE: NAM registra le architetture con inizializzatori statici che il linker altrimenti scarta.
  PUBLIC juce::juce_dsp juce::juce_audio_formats juce::juce_audio_processors "$<LINK_LIBRARY:WHOLE_ARCHIVE,NeuralAmpModelerCore>"
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
target_compile_definitions(pedallab_core PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=0)

# ---- Plugin / app standalone ----
juce_add_plugin(PedalLab
  COMPANY_NAME "Pedal Lab"
  PRODUCT_NAME "Pedal Lab"
  BUNDLE_ID com.pedallab.desktop
  PLUGIN_MANUFACTURER_CODE Pdlb
  PLUGIN_CODE Pdl1
  FORMATS Standalone VST3
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(PedalLab PRIVATE src/plugin/PluginProcessor.cpp src/plugin/PluginEditor.cpp)
target_compile_definitions(PedalLab PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(PedalLab PRIVATE pedallab_core juce::juce_audio_utils)
if(PEDALLAB_ASIO)
  target_compile_definitions(PedalLab PUBLIC JUCE_ASIO=1)
  target_include_directories(PedalLab PRIVATE "${ASIO_SDK_DIR}/common")
endif()

# ---- Tool di rendering offline ----
add_executable(pedallab-render src/tools/render_main.cpp)
target_link_libraries(pedallab-render PRIVATE pedallab_core)

# ---- Test ----
enable_testing()
add_subdirectory(tests)
