cmake_minimum_required(VERSION 3.21)
project(my_project LANGUAGES CXX)

set(PIGEON_PULSE_DIR vendor/PigeonPulse CACHE PATH "Directory of PigeonPulse")
add_subdirectory(${PIGEON_PULSE_DIR} pigeonpulse)

enable_testing()
add_executable(my_tests tests.cpp)
target_link_libraries(my_tests PRIVATE PigeonPulse::Main)
# adds the CTest test my_tests and names the program my_tests.pigeon
pigeon_pulse_add_test(NAME my_tests COMMAND my_tests)
