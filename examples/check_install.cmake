# Install TernTest into an empty prefix, then build and run a project which finds it there
function(run)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE output)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "${ARGN} failed:\n${output}")
    endif()
endfunction()

file(REMOVE_RECURSE "${WORK_DIR}")
set(toolchain -G ${GENERATOR} -DCMAKE_CXX_COMPILER=${COMPILER} "-DCMAKE_CXX_FLAGS=${FLAGS}"
    "-DCMAKE_EXE_LINKER_FLAGS=${LINKER_FLAGS}" "-DCMAKE_SHARED_LINKER_FLAGS=${LINKER_FLAGS}")

run(${CMAKE_COMMAND} -S ${SOURCE_DIR} -B ${WORK_DIR}/library ${toolchain} -DBUILD_SHARED_LIBS=${SHARED} -DCMAKE_BUILD_TYPE=Release
    -DTERN_BUILD_TESTS=OFF -DTERN_BUILD_DOCS=OFF -DTERN_INSTALL=ON)
run(${CMAKE_COMMAND} --build ${WORK_DIR}/library --config Release)
run(${CMAKE_COMMAND} --install ${WORK_DIR}/library --config Release --prefix ${WORK_DIR}/prefix)

file(COPY ${SOURCE_DIR}/examples/installed/CMakeLists.txt ${SOURCE_DIR}/examples/quickstart/tests.cpp
     DESTINATION ${WORK_DIR}/project)
# the project also asks for one merged report
file(READ ${WORK_DIR}/project/CMakeLists.txt lists)
string(REPLACE "enable_testing()\n" "enable_testing()\ntern_merge_reports(OUTPUT report.xml)\n" lists "${lists}")
file(WRITE ${WORK_DIR}/project/CMakeLists.txt "${lists}")
run(${CMAKE_COMMAND} -S ${WORK_DIR}/project -B ${WORK_DIR}/build ${toolchain}
    -DCMAKE_PREFIX_PATH=${WORK_DIR}/prefix -DTERN_VERSION=${VERSION})
run(${CMAKE_COMMAND} --build ${WORK_DIR}/build --config Release)
run(${CMAKE_CTEST_COMMAND} --test-dir ${WORK_DIR}/build -C Release --output-on-failure)
if(NOT EXISTS ${WORK_DIR}/build/report.xml)
    message(FATAL_ERROR "tern_merge_reports() of the package did not write the report")
endif()

# tern_add_test() of the package gives the program its name, and the completion is installed
file(GLOB_RECURSE programs ${WORK_DIR}/build/my_tests.tern ${WORK_DIR}/build/my_tests.tern.exe)
if(NOT programs)
    message(FATAL_ERROR "my_tests.tern was not built")
endif()
file(GLOB_RECURSE completions ${WORK_DIR}/prefix/*/zsh/site-functions/_tern)
if(NOT completions)
    message(FATAL_ERROR "The zsh completion was not installed")
endif()

# The FetchContent example has to take the installed package. It asks for one certain version, so put in the
# version which is being tested.
file(READ ${SOURCE_DIR}/examples/fetch/CMakeLists.txt fetch_lists)
string(REGEX REPLACE "FIND_PACKAGE_ARGS [0-9]+\\.[0-9]+" "FIND_PACKAGE_ARGS ${VERSION}" fetch_lists "${fetch_lists}")
file(WRITE ${WORK_DIR}/fetch/CMakeLists.txt "${fetch_lists}")
file(COPY ${SOURCE_DIR}/examples/quickstart/tests.cpp DESTINATION ${WORK_DIR}/fetch)

function(build_fetch_example name)
    run(${CMAKE_COMMAND} -S ${WORK_DIR}/fetch -B ${WORK_DIR}/${name} ${toolchain} ${ARGN})
    run(${CMAKE_COMMAND} --build ${WORK_DIR}/${name} --config Release)
    run(${CMAKE_CTEST_COMMAND} --test-dir ${WORK_DIR}/${name} -C Release --output-on-failure)
endfunction()

# Downloads are switched off, so this only works with the installed package
build_fetch_example(found -DCMAKE_PREFIX_PATH=${WORK_DIR}/prefix -DFETCHCONTENT_FULLY_DISCONNECTED=ON)
file(STRINGS ${WORK_DIR}/found/CMakeCache.txt package_dir REGEX "^TernTest_DIR:")
string(FIND "${package_dir}" "${WORK_DIR}/prefix" position)
if(position EQUAL -1)
    message(FATAL_ERROR "The installed package was not used: ${package_dir}")
endif()

# Without an installed package the sources are used. The test takes this checkout in place of a download.
build_fetch_example(fetched -DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=NEVER
                    -DFETCHCONTENT_SOURCE_DIR_TERNTEST=${SOURCE_DIR})
