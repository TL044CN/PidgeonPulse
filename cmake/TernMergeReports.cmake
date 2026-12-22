# Internal to tern_merge_reports() of TernAddTest.cmake, which runs this file as a CTest test:
#
#   cmake -DSTEP=clean|merge -DDIRECTORY=<directory> -DOUTPUT=<file> -P TernMergeReports.cmake
#
# <directory>/tests.cmake lists the test programs, one add_report(<CTest name> <id>) each. A program writes its
# report to <directory>/<id>.xml.
#
# clean deletes the reports of an earlier run. merge puts the reports of this run into <file>. Suites with the
# same name become one suite, and their test cases stay as they are. The script searches the text of the files
# for tags. This is safe because TernTest wrote them, and it escapes every '<' in names,
# messages and text, so that tags are only where they look like tags.
#
# The reports contain any text, so it must never become a CMake list, where ';' and '[' have a meaning.
# Keep the quotes around every variable which holds report text or a test name.
cmake_minimum_required(VERSION 3.21)

set(ids "")

function(add_report name id)
    list(APPEND ids ${id})
    set(ids "${ids}" PARENT_SCOPE)
    set(name_${id} "${name}" PARENT_SCOPE)
endfunction()

include("${DIRECTORY}/tests.cmake")

if(STEP STREQUAL "clean")
    foreach(id IN LISTS ids)
        file(REMOVE "${DIRECTORY}/${id}.xml")
    endforeach()
    file(REMOVE "${OUTPUT}")
    return()
elseif(NOT STEP STREQUAL "merge")
    message(FATAL_ERROR "STEP has to be clean or merge")
endif()

function(escape_attribute text result)
    string(REPLACE "&" "&amp;" text "${text}")
    string(REPLACE "<" "&lt;" text "${text}")
    string(REPLACE ">" "&gt;" text "${text}")
    string(REPLACE "\"" "&quot;" text "${text}")
    string(REPLACE "\t" "&#9;" text "${text}")
    string(REPLACE "\n" "&#10;" text "${text}")
    string(REPLACE "\r" "&#13;" text "${text}")
    set(${result} "${text}" PARENT_SCOPE)
endfunction()

# math() knows integers only, so times are counted in microseconds
function(format_seconds microseconds result)
    math(EXPR whole "${microseconds} / 1000000")
    math(EXPR fraction "${microseconds} % 1000000 + 1000000")
    string(SUBSTRING "${fraction}" 1 6 fraction)
    set(${result} "${whole}.${fraction}" PARENT_SCOPE)
endfunction()

# Take a report apart. Sets "complete" if the file has a whole root element, and then "body", the text
# between the root tags, and the counts of the root.
function(read_report file)
    set(complete FALSE PARENT_SCOPE)
    file(READ "${file}" content)
    string(FIND "${content}" "<testsuites " start)
    if(start EQUAL -1)
        return()
    endif()
    string(SUBSTRING "${content}" ${start} -1 content)

    # attribute values are escaped, so the first '>' ends the root tag
    string(FIND "${content}" ">" end)
    if(end EQUAL -1)
        return()
    endif()
    string(SUBSTRING "${content}" 0 ${end} tag)
    math(EXPR end "${end} + 1")
    string(SUBSTRING "${content}" ${end} -1 rest)

    set(body "")
    if(NOT tag MATCHES "/$")
        string(FIND "${rest}" "</testsuites>" close REVERSE)
        if(close EQUAL -1)
            return()
        endif()
        string(SUBSTRING "${rest}" 0 ${close} body)
        string(REGEX REPLACE "^\r?\n" "" body "${body}")
    endif()

    foreach(count IN ITEMS tests failures errors)
        if(NOT tag MATCHES " ${count}=\"([0-9]+)\"")
            return()
        endif()
        set(${count} ${CMAKE_MATCH_1} PARENT_SCOPE)
    endforeach()
    set(skipped 0)
    if(tag MATCHES " skipped=\"([0-9]+)\"")
        set(skipped ${CMAKE_MATCH_1})
    endif()
    if(NOT tag MATCHES " time=\"([0-9]+)\\.([0-9][0-9][0-9][0-9][0-9][0-9])\"")
        return()
    endif()
    # the 1 in front keeps math() from reading leading zeros as an octal number
    math(EXPR microseconds "${CMAKE_MATCH_1} * 1000000 + 1${CMAKE_MATCH_2} - 1000000")

    set(skipped ${skipped} PARENT_SCOPE)
    set(microseconds ${microseconds} PARENT_SCOPE)
    set(body "${body}" PARENT_SCOPE)
    set(complete TRUE PARENT_SCOPE)
endfunction()

# The suite which stands for a test program without a usable report
function(placeholder_suite name errors skipped problem result)
    string(CONCAT suite
        "  <testsuite name=\"${name}\" tests=\"1\" failures=\"0\" errors=\"${errors}\" skipped=\"${skipped}\""
        " time=\"0.000000\">\n"
        "    <testcase classname=\"${name}\" name=\"report\" time=\"0.000000\">\n"
        "      ${problem}\n"
        "    </testcase>\n"
        "  </testsuite>\n")
    set(${result} "${suite}" PARENT_SCOPE)
endfunction()

set(all_tests 0)
set(all_failures 0)
set(all_errors 0)
set(all_skipped 0)
set(all_microseconds 0)
set(keys "")

foreach(id IN LISTS ids)
    escape_attribute("${name_${id}}" name)
    set(file "${DIRECTORY}/${id}.xml")
    set(complete FALSE)
    if(NOT EXISTS "${file}")
        set(tests 1)
        set(failures 0)
        set(errors 0)
        set(skipped 1)
        set(microseconds 0)
        placeholder_suite("${name}" 0 1 "<skipped message=\"no report: the test was not selected, or the program \
did not start its tests\"/>" body)
    else()
        read_report("${file}")
        if(NOT complete)
            set(tests 1)
            set(failures 0)
            set(errors 1)
            set(skipped 0)
            set(microseconds 0)
            placeholder_suite("${name}" 1 0 "<error message=\"the report is incomplete\"/>" body)
        endif()
    endif()

    foreach(count IN ITEMS tests failures errors skipped microseconds)
        math(EXPR all_${count} "${all_${count}} + ${${count}}")
    endforeach()

    # add each suite of this report to the suite with the same name
    while(TRUE)
        string(FIND "${body}" "<testsuite " start)
        if(start EQUAL -1)
            break()
        endif()
        string(SUBSTRING "${body}" ${start} -1 body)
        string(FIND "${body}" ">" tag_end)
        string(FIND "${body}" "</testsuite>" close)
        string(SUBSTRING "${body}" 0 ${tag_end} tag)
        math(EXPR tag_end "${tag_end} + 1")
        math(EXPR length "${close} - ${tag_end}")
        string(SUBSTRING "${body}" ${tag_end} ${length} cases)
        string(SUBSTRING "${body}" ${close} -1 body)
        string(REGEX REPLACE "^\r?\n" "" cases "${cases}")
        string(REGEX REPLACE " +$" "" cases "${cases}")

        string(REGEX MATCH " name=\"([^\"]*)\"" _ "${tag}")
        set(suite_name "${CMAKE_MATCH_1}")
        # the name can be any text, so its hash stands for it in variable names and in the list
        string(SHA1 key "${suite_name}")
        if(NOT key IN_LIST keys)
            list(APPEND keys ${key})
            set(suite_name_${key} "${suite_name}")
            set(suite_cases_${key} "")
            foreach(count IN ITEMS tests failures errors skipped microseconds)
                set(suite_${count}_${key} 0)
            endforeach()
        endif()
        string(APPEND suite_cases_${key} "${cases}")

        foreach(count IN ITEMS tests failures errors skipped)
            if(tag MATCHES " ${count}=\"([0-9]+)\"")
                math(EXPR suite_${count}_${key} "${suite_${count}_${key}} + ${CMAKE_MATCH_1}")
            endif()
        endforeach()
        if(tag MATCHES " time=\"([0-9]+)\\.([0-9][0-9][0-9][0-9][0-9][0-9])\"")
            math(EXPR suite_microseconds_${key}
                "${suite_microseconds_${key}} + ${CMAKE_MATCH_1} * 1000000 + 1${CMAKE_MATCH_2} - 1000000")
        endif()
    endwhile()
endforeach()

set(suites "")
foreach(key IN LISTS keys)
    set(skipped "")
    if(suite_skipped_${key} GREATER 0)
        set(skipped " skipped=\"${suite_skipped_${key}}\"")
    endif()
    format_seconds(${suite_microseconds_${key}} time)
    string(APPEND suites
        "  <testsuite name=\"${suite_name_${key}}\" tests=\"${suite_tests_${key}}\""
        " failures=\"${suite_failures_${key}}\" errors=\"${suite_errors_${key}}\"${skipped} time=\"${time}\">\n"
        "${suite_cases_${key}}"
        "  </testsuite>\n")
endforeach()

format_seconds(${all_microseconds} time)
string(CONCAT report
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<testsuites name=\"TernTest\" tests=\"${all_tests}\" failures=\"${all_failures}\" errors=\"${all_errors}\""
    " skipped=\"${all_skipped}\" time=\"${time}\">\n"
    "${suites}"
    "</testsuites>\n")
file(WRITE "${OUTPUT}" "${report}")
