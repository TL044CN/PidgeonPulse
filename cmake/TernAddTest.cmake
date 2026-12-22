# tern_add_test(NAME <name> COMMAND <target> [<arg>...] [<option of add_test>...])
#
# Works like add_test() for an executable target of this build. It gives the file of <target> the suffix
# .tern (.tern.exe on Windows) and adds the CTest test <name>. The zsh completion finds test programs
# by this suffix.
#
# It links nothing: link TernTest::Main yourself, or call Tern::runMain() in your main().
# Call enable_testing() yourself.
#
# tern_merge_reports(OUTPUT <file>)
#
# After a CTest run, <file> is one JUnit XML report of all test programs which tern_add_test() adds in this
# directory and below. Call it before these calls. A relative <file> is below CMAKE_CURRENT_BINARY_DIR.
#
# CTest orders a test and its fixtures by name, and takes the first test which has a name. So the name of a
# test with a merged report has to be used only once in the whole project.
include_guard(GLOBAL)

# A directory property and not a variable, so that tern_merge_reports() also works inside a function
define_property(DIRECTORY PROPERTY _TERN_REPORTS_DIRECTORY INHERITED
    BRIEF_DOCS "Reports to merge" FULL_DOCS "Where tern_add_test() lets the tests write their reports")

function(tern_merge_reports)
    cmake_parse_arguments(arg "" "OUTPUT" "" ${ARGN})
    if("${arg_OUTPUT}" STREQUAL "" OR DEFINED arg_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "tern_merge_reports: use OUTPUT <file>")
    endif()
    get_property(called DIRECTORY PROPERTY _TERN_MERGE_REPORTS)
    if(called)
        message(FATAL_ERROR "tern_merge_reports: call it only once in a directory")
    endif()
    set_property(DIRECTORY PROPERTY _TERN_MERGE_REPORTS TRUE)

    get_filename_component(output "${arg_OUTPUT}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_BINARY_DIR}")
    set(directory "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/TernReports")
    file(WRITE "${directory}/tests.cmake" "")

    # the names of the two CTest tests need a number from the second report on
    get_property(reports GLOBAL PROPERTY _TERN_REPORTS_COUNT)
    math(EXPR reports "${reports} + 1")
    set_property(GLOBAL PROPERTY _TERN_REPORTS_COUNT ${reports})
    set(number "")
    if(reports GREATER 1)
        set(number "_${reports}")
    endif()

    # CTest runs these before and after all tests which require the fixture, also if it runs only some of them
    foreach(step IN ITEMS clean merge)
        add_test(NAME tern_reports_${step}${number}
            COMMAND ${CMAKE_COMMAND} -DSTEP=${step} "-DDIRECTORY=${directory}" "-DOUTPUT=${output}"
                    -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/TernMergeReports.cmake"
        )
    endforeach()
    set_property(TEST tern_reports_clean${number} PROPERTY FIXTURES_SETUP "${directory}")
    set_property(TEST tern_reports_merge${number} PROPERTY FIXTURES_CLEANUP "${directory}")
    set_property(DIRECTORY PROPERTY _TERN_REPORTS_DIRECTORY "${directory}")
endfunction()

function(tern_add_test)
    set(program "")
    list(FIND ARGV COMMAND index)
    math(EXPR index "${index} + 1")
    if(ARGV0 STREQUAL "NAME" AND index GREATER 0 AND index LESS ARGC)
        list(GET ARGV ${index} program)
    endif()

    set(type "")
    if(TARGET "${program}")
        get_target_property(aliased ${program} ALIASED_TARGET)
        if(aliased)
            set(program ${aliased})
        endif()
        get_target_property(type ${program} TYPE)
        get_target_property(imported ${program} IMPORTED)
    endif()
    if(NOT type STREQUAL "EXECUTABLE" OR imported)
        message(FATAL_ERROR "tern_add_test: use NAME <name> COMMAND <target>, "
            "where <target> is an executable target of this build")
    endif()

    set_target_properties(${program} PROPERTIES SUFFIX ".tern${CMAKE_EXECUTABLE_SUFFIX}")

    # a merged report would be written too early if its test had the name of an other test
    string(SHA1 key "${ARGV1}")
    get_property(other GLOBAL PROPERTY _TERN_TEST_${key})
    get_property(reports_directory DIRECTORY PROPERTY _TERN_REPORTS_DIRECTORY)
    set(kind plain)
    if(reports_directory)
        set(kind merged)
    endif()
    if(other AND (kind STREQUAL "merged" OR other STREQUAL "merged"))
        message(FATAL_ERROR "tern_add_test: the name \"${ARGV1}\" is already used. With tern_merge_reports(), "
            "test names have to be unique in the whole project.")
    endif()
    set_property(GLOBAL PROPERTY _TERN_TEST_${key} ${kind})

    if(NOT reports_directory)
        add_test(${ARGV})
        return()
    endif()

    # CTest names are unique in one directory only
    string(SHA1 id "${CMAKE_CURRENT_BINARY_DIR}/${ARGV1}")
    # --junit goes directly after the program, in front of the options of add_test(). Appending one argument
    # at a time keeps arguments with an escaped ';' as they are.
    set(arguments "")
    math(EXPR last "${ARGC} - 1")
    foreach(position RANGE ${last})
        list(APPEND arguments "${ARGV${position}}")
        if(position EQUAL index)
            list(APPEND arguments --junit "${reports_directory}/${id}.xml")
        endif()
    endforeach()
    add_test(${arguments})

    # the name is written as a bracket argument, which must not contain its own end
    set(level "==")
    while("${ARGV1}" MATCHES "]${level}]")
        string(APPEND level "=")
    endwhile()
    file(APPEND "${reports_directory}/tests.cmake" "add_report([${level}[${ARGV1}]${level}] ${id})\n")
    set_property(TEST "${ARGV1}" APPEND PROPERTY FIXTURES_REQUIRED "${reports_directory}")
endfunction()
