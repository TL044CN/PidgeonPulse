# pigeon_pulse_add_test(<target> <source>... [OWN_MAIN] [ARGS <arg>...])
#
# Adds a test program and its CTest test, both with the name <target>. The file of the program is
# <target>.pigeon (<target>.pigeon.exe on Windows). The zsh completion finds test programs by this name.
#
#   OWN_MAIN   The sources have their own main(), so link PigeonPulse::PigeonPulse instead of PigeonPulse::Main.
#              This main() has to call PigeonPulse::runMain().
#   ARGS       The arguments with which CTest runs the program.
#
# Call enable_testing() yourself.
include_guard(GLOBAL)

function(pigeon_pulse_add_test target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "OWN_MAIN" "" "ARGS")

    add_executable(${target} ${arg_UNPARSED_ARGUMENTS})
    if(arg_OWN_MAIN)
        target_link_libraries(${target} PRIVATE PigeonPulse::PigeonPulse)
    else()
        target_link_libraries(${target} PRIVATE PigeonPulse::Main)
    endif()
    set_target_properties(${target} PROPERTIES SUFFIX ".pigeon${CMAKE_EXECUTABLE_SUFFIX}")

    add_test(NAME ${target} COMMAND ${target} ${arg_ARGS})
endfunction()
