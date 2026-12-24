cmake_minimum_required(VERSION 3.25)
project(PedalLabDesktop VERSION 0.6.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
if(MSVC)
  add_compile_options(/utf-8) # sorgenti UTF-8: testi italiani con accenti
endif()

include(cmake/Dependencies.cmake)

# ---- Core DSP + preset, senza UI ----
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS src/dsp/*.cpp src/chain/*.cpp src/preset/*.cpp)
add_library(pedallab_core STATIC ${CORE_SOURCES} src/core_placeholder.cpp)
target_include_directories(pedallab_core PUBLIC src)
if(MSVC)
  target_compile_options(pedallab_core PRIVATE /MP4)
endif()
target_link_libraries(pedallab_core
  # WHOLE_ARCHIVE: NAM registra le architetture con inizializzatori statici che il linker altrimenti scarta.
  PUBLIC juce::juce_dsp juce::juce_audio_formats juce::juce_audio_processors "$<LINK_LIBRARY:WHOLE_ARCHIVE,NeuralAmpModelerCore>"
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
# La WebView serve solo all'app (proprietà PEDALLAB_WEB_UI del target che usa il core); test e tool ne fanno a meno.
target_compile_definitions(pedallab_core PUBLIC JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=0
  $<IF:$<BOOL:$<TARGET_PROPERTY:PEDALLAB_WEB_UI>>,JUCE_WEB_BROWSER=1,JUCE_WEB_BROWSER=0>)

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
  COPY_PLUGIN_AFTER_BUILD FALSE
  NEEDS_WEBVIEW2 TRUE)
target_sources(PedalLab PRIVATE src/plugin/PluginProcessor.cpp src/plugin/PluginEditor.cpp src/plugin/Bridge.cpp src/plugin/Updater.cpp)
set_target_properties(PedalLab PROPERTIES PEDALLAB_WEB_UI TRUE)
target_compile_definitions(PedalLab PUBLIC JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
  JUCE_ASIO=1) # header ASIO inclusi in JUCE, usati sotto GPLv3 (compatibile con l'AGPLv3 del progetto)

# Interfaccia web incorporata (servita dalla WebView tramite BinaryData). juce.js = helper JS di JUCE.
configure_file(${juce_SOURCE_DIR}/modules/juce_gui_extra/native/javascript/index.js
  ${CMAKE_CURRENT_BINARY_DIR}/ui/juce.js COPYONLY)
configure_file(${juce_SOURCE_DIR}/modules/juce_gui_extra/native/javascript/check_native_interop.js
  ${CMAKE_CURRENT_BINARY_DIR}/ui/check_native_interop.js COPYONLY)
juce_add_binary_data(PedalLabUi SOURCES ui/index.html ui/app.js ui/help.js ui/materials.js ui/pedals.js ui/style.css ${CMAKE_CURRENT_BINARY_DIR}/ui/juce.js
  ${CMAKE_CURRENT_BINARY_DIR}/ui/check_native_interop.js)
target_link_libraries(PedalLab PRIVATE pedallab_core PedalLabUi juce::juce_audio_utils juce::juce_gui_extra juce::juce_cryptography)

# ---- Tool di rendering offline ----
add_executable(pedallab-render src/tools/render_main.cpp)
target_link_libraries(pedallab-render PRIVATE pedallab_core)

# ---- Test ----
enable_testing()
add_subdirectory(tests)
