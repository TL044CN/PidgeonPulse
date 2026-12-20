cmake_minimum_required(VERSION 3.21)
project(my_project LANGUAGES CXX)

set(PIGEON_PULSE_VERSION "" CACHE STRING "MAJOR.MINOR to ask for, empty for any version")
find_package(PigeonPulse ${PIGEON_PULSE_VERSION} CONFIG REQUIRED)

add_executable(my_tests tests.cpp)
target_link_libraries(my_tests PRIVATE PigeonPulse::Main)

enable_testing()
add_test(NAME my_tests COMMAND my_tests)
