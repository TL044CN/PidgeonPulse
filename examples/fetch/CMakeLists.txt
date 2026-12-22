cmake_minimum_required(VERSION 3.24)
project(my_project LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(
    TernTest
    GIT_REPOSITORY https://github.com/tl044cn/TernTest.git
    GIT_TAG v4.5
    # search the system for an installed version 4.5 first, and only download if there is none
    FIND_PACKAGE_ARGS 4.5 CONFIG
)
FetchContent_MakeAvailable(TernTest)

enable_testing()
add_executable(my_tests tests.cpp)
target_link_libraries(my_tests PRIVATE TernTest::Main)
# adds the CTest test my_tests and names the program my_tests.tern
tern_add_test(NAME my_tests COMMAND my_tests)
