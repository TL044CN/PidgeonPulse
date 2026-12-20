cmake_minimum_required(VERSION 3.24)
project(my_project LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(
    PigeonPulse
    GIT_REPOSITORY https://github.com/tl044cn/PidgeonPulse.git
    GIT_TAG 4.2
    # search the system for an installed version 4.2 first, and only download if there is none
    FIND_PACKAGE_ARGS 4.2 CONFIG
)
FetchContent_MakeAvailable(PigeonPulse)

add_executable(my_tests tests.cpp)
target_link_libraries(my_tests PRIVATE PigeonPulse::Main)

enable_testing()
add_test(NAME my_tests COMMAND my_tests)
