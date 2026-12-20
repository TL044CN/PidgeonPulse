cmake_minimum_required(VERSION 3.21)

include(cmake/version.cmake)

project(PigeonPulse
    VERSION ${PROJECT_VERSION}
    DESCRIPTION "Unit Test Library"
    LANGUAGES CXX
)

option(PIGEON_PULSE_INSTALL "Add the install rules of PigeonPulse" ${PROJECT_IS_TOP_LEVEL})
option(PIGEON_PULSE_BUILD_TESTS "Build the tests of PigeonPulse itself" ${PROJECT_IS_TOP_LEVEL})
option(PIGEON_PULSE_BUILD_DOCS "Add the 'docs' target of PigeonPulse" ${PROJECT_IS_TOP_LEVEL})
option(BUILD_DOCS_ONLY "Configure only the documentation target" OFF)
option(PIGEON_PULSE_COVERAGE "Instrument PigeonPulse for coverage and add a 'coverage' target" OFF)

if(PIGEON_PULSE_BUILD_DOCS)
    include(cmake/doxygen.cmake)
    add_doxygen_input(
        include
        source
        docs/mainpage.dox
        docs/guides.dox
        docs/guide_getting_started.dox
        docs/guide_running.dox
        docs/guide_buildsystem.dox
        docs/guide_writing_tests.dox
        docs/guide_assertions.dox
        docs/guide_versioning.dox
    )
    finalize_doxygen_input()
endif()

# BUILD_DOCS_ONLY has no effect when PigeonPulse is part of another project
if(BUILD_DOCS_ONLY AND PROJECT_IS_TOP_LEVEL)
    return()
endif()

configure_file(source/Version.cpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/Version.cpp" @ONLY)

add_library(PigeonPulse
    source/Testable.cpp
    source/TestCollection.cpp
    source/TestController.cpp
    source/ProgressBar.cpp
    source/Report.cpp
    source/Runner.cpp
    source/Xml.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/generated/Version.cpp"
)
add_library(PigeonPulse::PigeonPulse ALIAS PigeonPulse)
target_compile_features(PigeonPulse PUBLIC cxx_std_20)
target_include_directories(PigeonPulse PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
# The ABI can change with each minor version, so the soname holds MAJOR.MINOR
set_target_properties(PigeonPulse PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    WINDOWS_EXPORT_ALL_SYMBOLS ON
)

# Optional main() that runs all registered tests. Always static, a program has to contain its own main().
add_library(PigeonPulseMain STATIC source/PigeonPulse.cpp)
add_library(PigeonPulse::Main ALIAS PigeonPulseMain)
target_link_libraries(PigeonPulseMain PUBLIC PigeonPulse)

if(PROJECT_IS_TOP_LEVEL AND NOT MSVC)
    target_compile_options(PigeonPulse PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(PigeonPulseMain PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(PIGEON_PULSE_INSTALL)
    include(cmake/install.cmake)
endif()

if(PIGEON_PULSE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
    add_subdirectory(examples)
endif()

if(PIGEON_PULSE_COVERAGE)
    include(cmake/Coverage.cmake)
endif()
