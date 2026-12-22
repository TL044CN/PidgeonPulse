cmake_minimum_required(VERSION 3.21)
project(my_project LANGUAGES CXX)

set(PIGEON_PULSE_VERSION "" CACHE STRING "MAJOR.MINOR to ask for, empty for any version")
find_package(PigeonPulse ${PIGEON_PULSE_VERSION} CONFIG REQUIRED)

enable_testing()
# builds my_tests.pigeon, links PigeonPulse::Main and adds the CTest test my_tests
pigeon_pulse_add_test(my_tests tests.cpp)
