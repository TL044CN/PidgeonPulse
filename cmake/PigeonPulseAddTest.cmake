# pigeon_pulse_add_test(NAME <name> COMMAND <target> [<arg>...] [<option of add_test>...])
#
# Works like add_test() for an executable target of this build. It gives the file of <target> the suffix
# .pigeon (.pigeon.exe on Windows) and adds the CTest test <name>. The zsh completion finds test programs
# by this suffix.
#
# It links nothing: link PigeonPulse::Main yourself, or call PigeonPulse::runMain() in your main().
# Call enable_testing() yourself.
include_guard(GLOBAL)

function(pigeon_pulse_add_test)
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
        message(FATAL_ERROR "pigeon_pulse_add_test: use NAME <name> COMMAND <target>, "
            "where <target> is an executable target of this build")
    endif()

    set_target_properties(${program} PROPERTIES SUFFIX ".pigeon${CMAKE_EXECUTABLE_SUFFIX}")
    add_test(${ARGV})
endfunction()
