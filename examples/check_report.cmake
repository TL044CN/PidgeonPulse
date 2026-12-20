execute_process(COMMAND "${PROGRAM}" OUTPUT_VARIABLE report RESULT_VARIABLE result)
if(result EQUAL 0)
    message(FATAL_ERROR "A program with failing tests must not return 0")
endif()

# Remove what differs between machines and commits
string(REPLACE "\r" "" report "${report}")
string(REGEX REPLACE "File: [^\n]*failing\\.cpp" "File: failing.cpp" report "${report}")
string(REGEX REPLACE "PigeonPulse [0-9]+\\.[0-9]+\\.[0-9]+" "PigeonPulse 4.2.0" report "${report}")

file(READ "${EXPECTED}" expected)
string(REPLACE "\r" "" expected "${expected}")
if(NOT report STREQUAL expected)
    message(FATAL_ERROR "The report differs from ${EXPECTED}:\n${report}")
endif()
