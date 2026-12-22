# Test programs whose reports check_merge_reports.cmake merges. Some of them fail on purpose.
cmake_minimum_required(VERSION 3.21)
project(merge_reports LANGUAGES CXX)

set(TERN_DIR "" CACHE PATH "The sources of TernTest")
add_subdirectory(${TERN_DIR} TernTest)

enable_testing()
tern_merge_reports(OUTPUT merged.xml)

# passing and failing have a collection with the same name
foreach(program IN ITEMS passing failing crashing)
    add_executable(${program} ${program}.cpp)
    target_link_libraries(${program} PRIVATE TernTest::Main)
endforeach()

# an argument of its own, and an option of add_test() behind the arguments
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/work)
tern_add_test(NAME passing COMMAND passing --junit own.xml WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/work)
tern_add_test(NAME failing COMMAND failing)
tern_add_test(NAME crashing COMMAND crashing)

# a test with a fixture of the project, in addition to the one of the reports
add_test(NAME own_setup COMMAND ${CMAKE_COMMAND} -E echo setup)
set_tests_properties(own_setup PROPERTIES FIXTURES_SETUP own)
tern_add_test(NAME "with fixture & \"quotes\"" COMMAND passing)
set_property(TEST "with fixture & \"quotes\"" APPEND PROPERTY FIXTURES_REQUIRED own)

# this directory is part of the report above, the other one has a report of its own
add_subdirectory(sub)
add_subdirectory(other)
