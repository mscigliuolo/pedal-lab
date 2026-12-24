file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test_*.cpp)
add_executable(pedallab_tests ${TEST_SOURCES}
  ${CMAKE_CURRENT_SOURCE_DIR}/legacy/SignalChain.cpp # catena v1: riferimento per i confronti
  ${CMAKE_CURRENT_SOURCE_DIR}/legacy/ChainParams.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/plugin/PluginProcessor.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/EditorStub.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/plugin/Bridge.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/plugin/Updater.cpp)
target_link_libraries(pedallab_tests PRIVATE pedallab_core juce::juce_cryptography Catch2::Catch2WithMain)
target_compile_definitions(pedallab_tests PRIVATE
  PEDALLAB_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data"
  PEDALLAB_UI_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../ui"
  PEDALLAB_NAM_MODELS="${NAM_EXAMPLE_MODELS_DIR}")
if(MSVC)
  target_compile_options(pedallab_tests PRIVATE /MP4)
endif()
include(${catch2_SOURCE_DIR}/extras/Catch.cmake)
catch_discover_tests(pedallab_tests)

# ---- Test del tool di rendering (CTest esegue il programma) ----
add_executable(pedallab_wavtool wavtool_main.cpp)
target_link_libraries(pedallab_wavtool PRIVATE juce::juce_audio_formats juce::juce_recommended_config_flags)
target_compile_definitions(pedallab_wavtool PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=0)
add_dependencies(pedallab_tests pedallab_wavtool pedallab-render)
add_test(NAME render_cli COMMAND ${CMAKE_COMMAND}
  -DRENDER=$<TARGET_FILE:pedallab-render> -DWAVTOOL=$<TARGET_FILE:pedallab_wavtool>
  -DMODEL=${NAM_EXAMPLE_MODELS_DIR}/wavenet.nam -DWORK=${CMAKE_CURRENT_BINARY_DIR}/render_cli
  -P ${CMAKE_CURRENT_SOURCE_DIR}/test_render_cli.cmake)
