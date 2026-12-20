cmake_minimum_required(VERSION 3.21)

project(PigeonPulse
    VERSION 4.1.0
    DESCRIPTION "Unit Test Library"
    LANGUAGES CXX
)

option(PIGEON_PULSE_BUILD_TESTS "Build the tests of PigeonPulse itself" ${PROJECT_IS_TOP_LEVEL})
option(PIGEON_PULSE_COVERAGE "Instrument PigeonPulse for coverage and add a 'coverage' target" OFF)

add_library(PigeonPulse
    source/Testable.cpp
    source/TestCollection.cpp
    source/TestController.cpp
)
add_library(PigeonPulse::PigeonPulse ALIAS PigeonPulse)
target_compile_features(PigeonPulse PUBLIC cxx_std_20)
target_include_directories(PigeonPulse PUBLIC include)

# Optional main() that runs all registered tests
add_library(PigeonPulseMain STATIC source/PigeonPulse.cpp)
add_library(PigeonPulse::Main ALIAS PigeonPulseMain)
target_link_libraries(PigeonPulseMain PUBLIC PigeonPulse)

if(PROJECT_IS_TOP_LEVEL AND NOT MSVC)
    target_compile_options(PigeonPulse PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(PigeonPulseMain PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(PIGEON_PULSE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(PIGEON_PULSE_COVERAGE)
    include(cmake/Coverage.cmake)
endif()
