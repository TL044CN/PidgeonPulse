# Internal to tern_merge_reports() of TernAddTest.cmake, which runs this file as a CTest test:
#
#   cmake -DSTEP=clean|merge -DDIRECTORY=<directory> -DOUTPUT=<file> -P TernMergeReports.cmake
#
# <directory>/tests.cmake lists the test programs, one add_report(<CTest name> <id>) each. A program writes its
# report to <directory>/<id>.xml.
#
# clean deletes the reports of an earlier run. merge puts the reports of this run into <file>. It joins the
# text of the files as it is. This is safe because TernTest wrote them, and it escapes every '<' in names,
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
set(suites "")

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
        if(complete)
            # test programs can have collections with the same name, so each name gets the CTest name in front
            string(REPLACE "<testsuite name=\"" "<testsuite name=\"${name}." body "${body}")
            string(REPLACE "<testcase classname=\"" "<testcase classname=\"${name}." body "${body}")
        else()
            set(tests 1)
            set(failures 0)
            set(errors 1)
            set(skipped 0)
            set(microseconds 0)
            placeholder_suite("${name}" 1 0 "<error message=\"the report is incomplete\"/>" body)
        endif()
    endif()

    string(APPEND suites "${body}")
    foreach(count IN ITEMS tests failures errors skipped microseconds)
        math(EXPR all_${count} "${all_${count}} + ${${count}}")
    endforeach()
endforeach()

format_seconds(${all_microseconds} time)
string(CONCAT report
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<testsuites name=\"TernTest\" tests=\"${all_tests}\" failures=\"${all_failures}\" errors=\"${all_errors}\""
    " skipped=\"${all_skipped}\" time=\"${time}\">\n"
    "${suites}"
    "</testsuites>\n")
file(WRITE "${OUTPUT}" "${report}")
