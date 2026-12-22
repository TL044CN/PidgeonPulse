cmake_minimum_required(VERSION 3.24)
project(my_project LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(
    PigeonPulse
    GIT_REPOSITORY https://github.com/tl044cn/PigeonPulse.git
    GIT_TAG v4.4
    # search the system for an installed version 4.4 first, and only download if there is none
    FIND_PACKAGE_ARGS 4.4 CONFIG
)
FetchContent_MakeAvailable(PigeonPulse)

enable_testing()
# builds my_tests.pigeon, links PigeonPulse::Main and adds the CTest test my_tests
pigeon_pulse_add_test(my_tests tests.cpp)
