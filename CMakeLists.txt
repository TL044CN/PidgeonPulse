# The caller's choice for CMP0224 (ctest --repeat with fixtures), which cmake_minimum_required() resets
if(POLICY CMP0224)
    cmake_policy(GET CMP0224 _tern_cmp0224)
endif()

cmake_minimum_required(VERSION 3.21)

include(cmake/version.cmake)

project(TernTest
    VERSION ${PROJECT_VERSION}
    DESCRIPTION "Unit Test Library"
    LANGUAGES CXX
)

option(TERN_INSTALL "Add the install rules of TernTest" ${PROJECT_IS_TOP_LEVEL})
option(TERN_BUILD_TESTS "Build the tests of TernTest itself" ${PROJECT_IS_TOP_LEVEL})
option(TERN_BUILD_DOCS "Add the 'docs' target of TernTest" ${PROJECT_IS_TOP_LEVEL})
option(BUILD_DOCS_ONLY "Configure only the documentation target" OFF)
option(TERN_COVERAGE "Instrument TernTest for coverage and add a 'coverage' target" OFF)

if(TERN_BUILD_DOCS)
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

if(BUILD_DOCS_ONLY AND PROJECT_IS_TOP_LEVEL)
    return()
endif()

configure_file(source/Version.cpp.in "${CMAKE_CURRENT_BINARY_DIR}/generated/Version.cpp" @ONLY)

add_library(TernTest
    source/Testable.cpp
    source/TestCollection.cpp
    source/TestController.cpp
    source/ProgressBar.cpp
    source/Report.cpp
    source/Runner.cpp
    source/Xml.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/generated/Version.cpp"
)
add_library(TernTest::TernTest ALIAS TernTest)
target_compile_features(TernTest PUBLIC cxx_std_20)
target_include_directories(TernTest PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
set_target_properties(TernTest PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    WINDOWS_EXPORT_ALL_SYMBOLS ON
)

add_library(TernTestMain STATIC source/Tern.cpp)
add_library(TernTest::Main ALIAS TernTestMain)
target_link_libraries(TernTestMain PUBLIC TernTest)

# the functions keep the policies which are set here
if(_tern_cmp0224)
    cmake_policy(SET CMP0224 ${_tern_cmp0224})
endif()
include(cmake/TernAddTest.cmake)

if(PROJECT_IS_TOP_LEVEL AND NOT MSVC)
    target_compile_options(TernTest PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(TernTestMain PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TERN_INSTALL)
    include(cmake/install.cmake)
endif()

if(TERN_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
    add_subdirectory(examples)
endif()

if(TERN_COVERAGE)
    include(cmake/Coverage.cmake)
endif()
