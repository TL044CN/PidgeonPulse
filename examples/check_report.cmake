file(REMOVE "${XML}")
execute_process(COMMAND "${PROGRAM}" --junit "${XML}" OUTPUT_VARIABLE report RESULT_VARIABLE result)
if(NOT result EQUAL 1)
    message(FATAL_ERROR "A program with failing tests must return 1, not ${result}")
endif()

# Remove what differs between machines, runs and commits, then compare
function(check text expected_file)
    string(REPLACE "\r" "" text "${text}")
    string(REGEX REPLACE "File: [^\n]*failing\\.cpp" "File: failing.cpp" text "${text}")
    string(REGEX REPLACE "PigeonPulse [0-9]+\\.[0-9]+\\.[0-9]+" "PigeonPulse 4.2.0" text "${text}")
    string(REGEX REPLACE "[0-9]+\\.[0-9]+ ms" "0.012 ms" text "${text}")
    string(REGEX REPLACE "time=\"[0-9.]+\"" "time=\"0.000012\"" text "${text}")

    file(READ "${expected_file}" expected)
    string(REPLACE "\r" "" expected "${expected}")
    if(NOT text STREQUAL expected)
        message(FATAL_ERROR "The report differs from ${expected_file}:\n${text}")
    endif()
endfunction()

check("${report}" "${EXPECTED}")
file(READ "${XML}" xml)
check("${xml}" "${EXPECTED_XML}")

execute_process(COMMAND "${PROGRAM}" --verbose OUTPUT_VARIABLE verbose_report)
check("${verbose_report}" "${EXPECTED_VERBOSE}")
