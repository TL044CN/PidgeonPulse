# Part of the report of the directory above
add_executable(below ../passing.cpp)
target_link_libraries(below PRIVATE TernTest::Main)
tern_add_test(NAME below COMMAND below)

# CTest would write the report before this test is done, so this is an error
option(DUPLICATE_NAME "Add a test with the name of a test in the directory above" OFF)
if(DUPLICATE_NAME)
    tern_add_test(NAME passing COMMAND below)
endif()
