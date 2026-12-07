file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test_*.cpp)
add_executable(pedallab_tests ${TEST_SOURCES})
target_link_libraries(pedallab_tests PRIVATE pedallab_core Catch2::Catch2WithMain)
target_compile_definitions(pedallab_tests PRIVATE
  PEDALLAB_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data"
  PEDALLAB_NAM_MODELS="${NAM_EXAMPLE_MODELS_DIR}")
include(${catch2_SOURCE_DIR}/extras/Catch.cmake)
catch_discover_tests(pedallab_tests)
