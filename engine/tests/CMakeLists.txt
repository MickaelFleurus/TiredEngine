file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS *.cpp)

enable_testing()
add_executable(angine_tests ${TEST_SOURCES})
target_link_libraries(angine_tests PRIVATE Angine_LIB GTest::gtest_main)
target_compile_definitions(angine_tests PRIVATE
    ENGINE_ASSETS_DIR="${CMAKE_SOURCE_DIR}/engine/assets")
add_test(NAME angine_tests COMMAND angine_tests)
