# Build the project in merge_reports, run its tests with CTest and check the merged report
function(run)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE output)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "${ARGN} failed:\n${output}")
    endif()
endfunction()

file(REMOVE_RECURSE "${WORK_DIR}")
set(toolchain -G ${GENERATOR} -DCMAKE_CXX_COMPILER=${COMPILER} "-DCMAKE_CXX_FLAGS=${FLAGS}"
    "-DCMAKE_EXE_LINKER_FLAGS=${LINKER_FLAGS}")

set(build ${WORK_DIR}/build)
run(${CMAKE_COMMAND} -S ${SOURCE_DIR}/tests/merge_reports -B ${build} ${toolchain} -DTERN_DIR=${SOURCE_DIR})
run(${CMAKE_COMMAND} --build ${build} --config Release)

find_program(xmllint xmllint)

# Run CTest, which has to fail or not, and read the report. It has to have these counts in its root.
function(check_run fails tests failures errors skipped)
    execute_process(COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${build} -C Release --output-on-failure ${ARGN}
                    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE output)
    if((fails AND result EQUAL 0) OR (NOT fails AND NOT result EQUAL 0))
        message(FATAL_ERROR "CTest ${ARGN} returned ${result}:\n${output}")
    endif()

    file(READ ${build}/merged.xml report)
    set(root "<testsuites name=\"TernTest\" tests=\"${tests}\" failures=\"${failures}\" errors=\"${errors}\" \
skipped=\"${skipped}\" time=")
    string(FIND "${report}" "${root}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "CTest ${ARGN}: expected ${root}\nin\n${report}\n${output}")
    endif()
    if(xmllint)
        run(${xmllint} --noout ${build}/merged.xml)
    endif()
    set(report "${report}" PARENT_SCOPE)
endfunction()

function(expect text)
    string(FIND "${report}" "${text}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "The report does not contain ${text}:\n${report}")
    endif()
endfunction()

# All tests, in parallel. The crash is an error.
check_run(TRUE 6 1 1 0 -j4)
expect("<testsuite name=\"passing.shared\" tests=\"1\" failures=\"0\" errors=\"0\"")
expect("<testsuite name=\"failing.shared\" tests=\"2\" failures=\"1\" errors=\"0\"")
expect("<testsuite name=\"crashing.TernTest\" tests=\"1\" failures=\"0\" errors=\"1\"")
expect("<testcase classname=\"crashing.TernTest\" name=\"unfinishedRun\"")
expect("<error message=\"the run did not finish\">")
expect("<testsuite name=\"with fixture &amp; &quot;quotes&quot;.shared\"")
expect("<testsuite name=\"below.shared\"")
if(NOT EXISTS ${build}/work/own.xml)
    message(FATAL_ERROR "The --junit argument of a test was not used")
endif()

# The second report has its own tests only
file(READ ${build}/other/other.xml other)
string(FIND "${other}" "<testsuites name=\"TernTest\" tests=\"1\" failures=\"0\" errors=\"0\" skipped=\"0\"" position)
if(position EQUAL -1)
    message(FATAL_ERROR "Unexpected second report:\n${other}")
endif()

# Some tests only: the others are skipped, and nothing is left of the run before
check_run(FALSE 5 0 0 3 -R "^(passing|below)$")
expect("<testsuite name=\"failing\" tests=\"1\" failures=\"0\" errors=\"0\" skipped=\"1\"")
expect("<testsuite name=\"crashing\" tests=\"1\" failures=\"0\" errors=\"0\" skipped=\"1\"")
expect("<testsuite name=\"passing.shared\"")
expect("<testsuite name=\"below.shared\"")

# Repeated tests, also one with a second fixture
check_run(FALSE 5 0 0 3 -j4 -R "^(passing|with fixture.*)$" --repeat until-pass:2)
check_run(TRUE 6 1 1 0 -j4 --repeat until-pass:2)

execute_process(COMMAND ${CMAKE_COMMAND} -S ${SOURCE_DIR}/tests/merge_reports -B ${build} -DDUPLICATE_NAME=ON
                RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE output)
if(result EQUAL 0 OR NOT output MATCHES "the name \"passing\" is already used")
    message(FATAL_ERROR "A test name which is used twice has to be an error:\n${output}")
endif()
