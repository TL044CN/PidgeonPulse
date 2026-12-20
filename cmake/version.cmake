# Version of the project, taken from the Git tags.
#
# A tag holds MAJOR.MINOR only, for example "1.2" or "v2.0". PATCH is the number of commits on the first-parent
# line since the tag. A tag "1.2" with 3 commits after it gives 1.2.3.
#
# Include this file before project(). It sets:
#   PROJECT_VERSION      MAJOR.MINOR.PATCH, for example 1.2.3
#   PROJECT_GIT_HASH     the short hash of HEAD, or "unknown"
#
# Rules:
#   - A tag can be "v1.2" or "1.2". The nearest one is used.
#   - Make annotated tags (git tag -a 1.2 -m "..."). If two tags are on one commit, git prefers the newer
#     annotated tag. A lightweight tag has no date, so git can pick the older one.
#   - Use the first-parent line, so a merged feature branch does not change the PATCH number of main.
#   - Fetch the tags and the full history. A shallow clone has no tags, and the version falls back to the default.
#   - CMake reads the version when it configures. A new tag does not change the version until you configure again.
find_package(Git QUIET)

set(PROJECT_VERSION_DEFAULT_MAJOR_MINOR "4.3")
set(PROJECT_GIT_HASH "unknown")

# Only trust Git if this directory is the root of its own repository. A copy of the sources inside
# another project must not take the version of that project.
set(_git_is_own_repository OFF)
if(Git_FOUND)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --show-toplevel
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE _git_toplevel
        ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(_git_toplevel)
        file(REAL_PATH "${_git_toplevel}" _git_toplevel)
        file(REAL_PATH "${CMAKE_CURRENT_SOURCE_DIR}" _source_dir)
        if(_git_toplevel STREQUAL _source_dir)
            set(_git_is_own_repository ON)
        endif()
    endif()
endif()

if(_git_is_own_repository)
    # One call with both spellings, so that the nearest tag wins and not the first spelling which has a tag
    execute_process(
        COMMAND ${GIT_EXECUTABLE} describe --first-parent --tags --long --match "v[0-9]*.[0-9]*" --match "[0-9]*.[0-9]*" HEAD
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE _git_describe
        ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )

    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE _git_hash
        ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(_git_hash)
        set(PROJECT_GIT_HASH "${_git_hash}")
    endif()

    if(_git_describe)
        # --long always adds "-<commits since the tag>-g<hash>", also when the count is 0
        string(REGEX MATCH "^(.*)-([0-9]+)-g[0-9a-fA-F]+$" _ "${_git_describe}")
        set(_tag_name "${CMAKE_MATCH_1}")
        set(_commits_since_tag "${CMAKE_MATCH_2}")

        string(REGEX REPLACE "^v" "" _tag_name "${_tag_name}")
        if(_tag_name MATCHES "^([0-9]+)\\.([0-9]+)")
            set(PROJECT_VERSION "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}.${_commits_since_tag}")
            message(STATUS "Version ${PROJECT_VERSION} from the tag '${_tag_name}' and ${_commits_since_tag} commit(s)")
        else()
            set(PROJECT_VERSION "${PROJECT_VERSION_DEFAULT_MAJOR_MINOR}.${_commits_since_tag}")
            message(STATUS "The tag '${_tag_name}' has no MAJOR.MINOR. Version ${PROJECT_VERSION}")
        endif()
    else()
        execute_process(
            COMMAND ${GIT_EXECUTABLE} rev-list --first-parent --count HEAD
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            OUTPUT_VARIABLE _commit_count
            ERROR_QUIET
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        if(NOT _commit_count)
            set(_commit_count 0)
        endif()
        set(PROJECT_VERSION "${PROJECT_VERSION_DEFAULT_MAJOR_MINOR}.${_commit_count}")
        message(STATUS "No matching tag. Version ${PROJECT_VERSION} from the commit count")
    endif()

    # Configure again when HEAD moves, so that a new commit gives a new version
    foreach(_git_file HEAD logs/HEAD packed-refs)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} rev-parse --git-path ${_git_file}
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            OUTPUT_VARIABLE _git_path
            ERROR_QUIET
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        if(_git_path)
            get_filename_component(_git_path "${_git_path}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
            if(EXISTS "${_git_path}")
                set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_git_path}")
            endif()
        endif()
    endforeach()
else()
    set(PROJECT_VERSION "${PROJECT_VERSION_DEFAULT_MAJOR_MINOR}.0")
    message(STATUS "No Git repository. Version ${PROJECT_VERSION}")
endif()
