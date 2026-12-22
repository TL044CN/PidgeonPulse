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
if(NOT MSVC)
    target_compile_options(PigeonPulse_tests PRIVATE -Wall -Wextra -Werror)
endif()

include(Catch)
catch_discover_tests(PigeonPulse_tests)

foreach(outcome passing failing)
    add_executable(PigeonPulse_main_${outcome} main_${outcome}.cpp)
    target_link_libraries(PigeonPulse_main_${outcome} PRIVATE PigeonPulse::Main)
    pigeon_pulse_add_test(NAME PigeonPulse_main_${outcome} COMMAND PigeonPulse_main_${outcome})
endforeach()
set_tests_properties(PigeonPulse_main_failing PROPERTIES WILL_FAIL TRUE)

# The zsh completion, in an interactive zsh. Exit code 77 means that this zsh cannot run the test.
find_program(PIGEON_PULSE_ZSH zsh)
add_test(NAME zsh_completion
    COMMAND ${PIGEON_PULSE_ZSH} -f ${CMAKE_CURRENT_SOURCE_DIR}/check_zsh_completion.zsh
            $<TARGET_FILE:PigeonPulse_main_passing> ${PROJECT_SOURCE_DIR}/completions
            ${CMAKE_CURRENT_BINARY_DIR}/zsh_completion
)
set_tests_properties(zsh_completion PROPERTIES SKIP_RETURN_CODE 77)
if(NOT PIGEON_PULSE_ZSH)
    set_tests_properties(zsh_completion PROPERTIES DISABLED TRUE)
endif()

# The test name and the arguments of pigeon_pulse_add_test() do not have to match the target
pigeon_pulse_add_test(NAME PigeonPulse_main_verbose COMMAND PigeonPulse_main_passing --verbose)
set_tests_properties(PigeonPulse_main_verbose PROPERTIES PASS_REGULAR_EXPRESSION "Numbers")
