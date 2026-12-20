find_package(Catch2 3 QUIET)
if(NOT Catch2_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.9.1
    )
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
endif()

add_executable(PigeonPulse_tests test_pigeon_pulse.cpp)
target_link_libraries(PigeonPulse_tests PRIVATE PigeonPulse Catch2::Catch2WithMain)
target_include_directories(PigeonPulse_tests PRIVATE ${PROJECT_SOURCE_DIR}/source)
# The macros and templates of the library must not cause warnings in the code which uses them
if(NOT MSVC)
    target_compile_options(PigeonPulse_tests PRIVATE -Wall -Wextra -Werror)
endif()

include(Catch)
catch_discover_tests(PigeonPulse_tests)

# PigeonPulse::Main has to report the result through its exit code
foreach(outcome passing failing)
    add_executable(PigeonPulse_main_${outcome} main_${outcome}.cpp)
    target_link_libraries(PigeonPulse_main_${outcome} PRIVATE PigeonPulse::Main)
    add_test(NAME PigeonPulse_main_${outcome} COMMAND PigeonPulse_main_${outcome})
endforeach()
set_tests_properties(PigeonPulse_main_failing PROPERTIES WILL_FAIL TRUE)
