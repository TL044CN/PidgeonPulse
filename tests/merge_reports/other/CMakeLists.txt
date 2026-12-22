# A second report in the same project
# also works if a function of the project makes the call
function(add_report_of_this_directory)
    tern_merge_reports(OUTPUT other.xml)
endfunction()
add_report_of_this_directory()

add_executable(other ../passing.cpp)
target_link_libraries(other PRIVATE TernTest::Main)
tern_add_test(NAME other COMMAND other)
