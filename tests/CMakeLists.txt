file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test_*.cpp)

add_executable(minigraph_tests framework/mini_test_main.cpp ${TEST_SOURCES})
target_include_directories(minigraph_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/framework)
target_link_libraries(minigraph_tests PRIVATE mini_graph)

add_test(NAME minigraph_tests COMMAND minigraph_tests)
