cmake_minimum_required(VERSION 3.21)
project(my_project LANGUAGES CXX)

set(TERN_DIR vendor/TernTest CACHE PATH "Directory of TernTest")
add_subdirectory(${TERN_DIR} terntest)

enable_testing()
add_executable(my_tests tests.cpp)
target_link_libraries(my_tests PRIVATE TernTest::Main)
# adds the CTest test my_tests and names the program my_tests.tern
tern_add_test(NAME my_tests COMMAND my_tests)
