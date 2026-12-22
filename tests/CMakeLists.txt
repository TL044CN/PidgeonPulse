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

add_executable(TernTest_tests test_tern.cpp)
target_link_libraries(TernTest_tests PRIVATE TernTest Catch2::Catch2WithMain)
target_include_directories(TernTest_tests PRIVATE ${PROJECT_SOURCE_DIR}/source)
if(NOT MSVC)
    target_compile_options(TernTest_tests PRIVATE -Wall -Wextra -Werror)
endif()

include(Catch)
catch_discover_tests(TernTest_tests)

foreach(outcome passing failing)
    add_executable(TernTest_main_${outcome} main_${outcome}.cpp)
    target_link_libraries(TernTest_main_${outcome} PRIVATE TernTest::Main)
    tern_add_test(NAME TernTest_main_${outcome} COMMAND TernTest_main_${outcome})
endforeach()
set_tests_properties(TernTest_main_failing PROPERTIES WILL_FAIL TRUE)

# The zsh completion, in an interactive zsh. Exit code 77 means that this zsh cannot run the test.
find_program(TERN_ZSH zsh)
add_test(NAME zsh_completion
    COMMAND ${TERN_ZSH} -f ${CMAKE_CURRENT_SOURCE_DIR}/check_zsh_completion.zsh
            $<TARGET_FILE:TernTest_main_passing> ${PROJECT_SOURCE_DIR}/completions
            ${CMAKE_CURRENT_BINARY_DIR}/zsh_completion
)
set_tests_properties(zsh_completion PROPERTIES SKIP_RETURN_CODE 77)
if(NOT TERN_ZSH)
    set_tests_properties(zsh_completion PROPERTIES DISABLED TRUE)
endif()

# The test name and the arguments of tern_add_test() do not have to match the target
tern_add_test(NAME TernTest_main_verbose COMMAND TernTest_main_passing --verbose)
set_tests_properties(TernTest_main_verbose PROPERTIES PASS_REGULAR_EXPRESSION "Numbers")

# One JUnit report for several test programs: the script which merges, and a project which uses it
add_test(NAME merge_script
    COMMAND ${CMAKE_COMMAND} -DSCRIPT=${PROJECT_SOURCE_DIR}/cmake/TernMergeReports.cmake
            -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/merge_script -P ${CMAKE_CURRENT_SOURCE_DIR}/check_merge_script.cmake
)
add_test(NAME merge_reports
    COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${PROJECT_SOURCE_DIR} -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/merge_reports
            -DGENERATOR=${CMAKE_GENERATOR} -DCOMPILER=${CMAKE_CXX_COMPILER} "-DFLAGS=${CMAKE_CXX_FLAGS}"
            "-DLINKER_FLAGS=${CMAKE_EXE_LINKER_FLAGS}" -P ${CMAKE_CURRENT_SOURCE_DIR}/check_merge_reports.cmake
)
