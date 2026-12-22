cmake_minimum_required(VERSION 3.21)
project(my_project LANGUAGES CXX)

set(PIGEON_PULSE_DIR vendor/PigeonPulse CACHE PATH "Directory of PigeonPulse")
add_subdirectory(${PIGEON_PULSE_DIR} pigeonpulse)

enable_testing()
# builds my_tests.pigeon, links PigeonPulse::Main and adds the CTest test my_tests
pigeon_pulse_add_test(my_tests tests.cpp)
