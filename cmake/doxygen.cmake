# Documentation system: one Doxygen set for this project.
#
#   add_doxygen_input(<files or directories>...)  Adds inputs to the set.
#   finalize_doxygen_input()                      Creates the 'docs' target. Call it one time.
include_guard(GLOBAL)

set_property(GLOBAL PROPERTY PIGEON_PULSE_DOXYGEN_INPUTS "")

function(add_doxygen_input)
    foreach(_path IN LISTS ARGN)
        get_filename_component(_path "${_path}" ABSOLUTE)
        if(NOT EXISTS "${_path}")
            message(FATAL_ERROR "add_doxygen_input: ${_path} does not exist")
        endif()
        set_property(GLOBAL APPEND PROPERTY PIGEON_PULSE_DOXYGEN_INPUTS "${_path}")
    endforeach()
endfunction()

function(finalize_doxygen_input)
    find_package(Doxygen OPTIONAL_COMPONENTS dot)
    if(NOT DOXYGEN_FOUND)
        message(STATUS "Doxygen not found - documentation target not available")
        return()
    endif()

    if(DOXYGEN_DOT_FOUND)
        set(DOXYGEN_HAVE_DOT YES)
    else()
        set(DOXYGEN_HAVE_DOT NO)
    endif()

    get_property(_inputs GLOBAL PROPERTY PIGEON_PULSE_DOXYGEN_INPUTS)
    list(REMOVE_DUPLICATES _inputs)

    # Doxygen splits INPUT at spaces, so each path needs quotes
    list(TRANSFORM _inputs REPLACE "^(.+)$" "\"\\1\"")
    list(JOIN _inputs " \\\n                         " DOXYGEN_INPUT)

    set(DOXYGEN_OUTPUT_DIR "${PROJECT_BINARY_DIR}/docs")
    set(_doxyfile "${PROJECT_BINARY_DIR}/doxygen/Doxyfile")
    configure_file("${PROJECT_SOURCE_DIR}/cmake/Doxyfile.in" "${_doxyfile}" @ONLY)

    add_custom_target(docs
        COMMAND ${CMAKE_COMMAND} -E make_directory "${DOXYGEN_OUTPUT_DIR}"
        COMMAND ${DOXYGEN_EXECUTABLE} "${_doxyfile}"
        COMMENT "Documentation: ${DOXYGEN_OUTPUT_DIR}/html/index.html"
        VERBATIM
    )
endfunction()
