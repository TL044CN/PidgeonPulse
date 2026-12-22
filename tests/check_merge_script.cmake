# Run TernMergeReports.cmake on reports which are written here
set(directory ${WORK_DIR}/reports)
set(output "${WORK_DIR}/out/merged.xml")
file(REMOVE_RECURSE "${WORK_DIR}")

function(merge step)
    execute_process(
        COMMAND ${CMAKE_COMMAND} -DSTEP=${step} -DDIRECTORY=${directory} -DOUTPUT=${output} -P ${SCRIPT}
        RESULT_VARIABLE result OUTPUT_VARIABLE log ERROR_VARIABLE log)
    if(NOT result EQUAL 0 OR NOT log STREQUAL "")
        message(FATAL_ERROR "${step} returned ${result}:\n${log}")
    endif()
endfunction()

file(WRITE ${directory}/tests.cmake [==[add_report([=[first test]=] first)
add_report([=[a & "b" <c>]=] second)
add_report([=[missing]=] third)
add_report([=[cut off]=] fourth)
add_report([=[empty]=] fifth)
add_report([=[same suite]=] sixth)
]==])

# text which CMake could take for a list, a variable or an escape
file(WRITE ${directory}/first.xml [==[<?xml version="1.0" encoding="UTF-8"?>
<testsuites name="TernTest" tests="2" failures="1" errors="0" time="0.999999">
  <testsuite name="text" tests="2" failures="1" errors="0" time="0.999999">
    <testcase classname="text" name="fails" time="0.999999">
      <failure message="a;b [c; d\;e ] [ ${f} @g@ \n">a;b [c; d\;e
] [ ${f} @g@ \n Grüße 🐦

</failure>
    </testcase>
    <testcase classname="text" name="passes;[" time="0.000000"/>
  </testsuite>
</testsuites>
]==])

file(WRITE ${directory}/second.xml [==[<?xml version="1.0" encoding="UTF-8"?>
<testsuites name="TernTest" tests="1" failures="0" errors="1" time="0.000012">
  <testsuite name="s" tests="1" failures="0" errors="1" time="0.000012">
    <testcase classname="s" name="throws" time="0.000012">
      <error message="&lt;testsuite name=&quot;">&lt;testcase classname="
</error>
    </testcase>
  </testsuite>
</testsuites>
]==])

file(WRITE ${directory}/fourth.xml [==[<?xml version="1.0" encoding="UTF-8"?>
<testsuites name="TernTest" tests="1" failures="0" errors="0" time="0.000001">
  <testsuite name="half" tests="1" failures="0" errors="0" time="0.000001">
]==])

file(WRITE ${directory}/fifth.xml [==[<?xml version="1.0" encoding="UTF-8"?>
<testsuites name="TernTest" tests="0" failures="0" errors="0" time="0.000000"/>
]==])

file(WRITE ${directory}/sixth.xml [==[<?xml version="1.0" encoding="UTF-8"?>
<testsuites name="TernTest" tests="1" failures="0" errors="0" time="0.000001">
  <testsuite name="text" tests="1" failures="0" errors="0" time="0.000001">
    <testcase classname="text" name="other" time="0.000001"/>
  </testsuite>
</testsuites>
]==])

merge(merge)

set(expected [==[<?xml version="1.0" encoding="UTF-8"?>
<testsuites name="TernTest" tests="6" failures="1" errors="2" skipped="1" time="1.000012">
  <testsuite name="text" tests="3" failures="1" errors="0" time="1.000000">
    <testcase classname="text" name="fails" time="0.999999">
      <failure message="a;b [c; d\;e ] [ ${f} @g@ \n">a;b [c; d\;e
] [ ${f} @g@ \n Grüße 🐦

</failure>
    </testcase>
    <testcase classname="text" name="passes;[" time="0.000000"/>
    <testcase classname="text" name="other" time="0.000001"/>
  </testsuite>
  <testsuite name="s" tests="1" failures="0" errors="1" time="0.000012">
    <testcase classname="s" name="throws" time="0.000012">
      <error message="&lt;testsuite name=&quot;">&lt;testcase classname="
</error>
    </testcase>
  </testsuite>
  <testsuite name="missing" tests="1" failures="0" errors="0" skipped="1" time="0.000000">
    <testcase classname="missing" name="report" time="0.000000">
      <skipped message="no report: the test was not selected, or the program did not start its tests"/>
    </testcase>
  </testsuite>
  <testsuite name="cut off" tests="1" failures="0" errors="1" time="0.000000">
    <testcase classname="cut off" name="report" time="0.000000">
      <error message="the report is incomplete"/>
    </testcase>
  </testsuite>
</testsuites>
]==])
file(READ "${output}" report)
string(REPLACE "\r" "" report "${report}")
if(NOT report STREQUAL expected)
    message(FATAL_ERROR "Unexpected report:\n${report}")
endif()

find_program(xmllint xmllint)
if(xmllint)
    execute_process(COMMAND ${xmllint} --noout "${output}" RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "The report is not well-formed")
    endif()
endif()

merge(clean)
file(GLOB left ${directory}/*.xml)
if(left OR EXISTS "${output}")
    message(FATAL_ERROR "Reports are left after clean: ${left}")
endif()
