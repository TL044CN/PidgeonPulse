# Install PigeonPulse into an empty prefix, then build and run a project which finds it there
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
    -DPIGEON_PULSE_BUILD_TESTS=OFF -DPIGEON_PULSE_BUILD_DOCS=OFF -DPIGEON_PULSE_INSTALL=ON)
run(${CMAKE_COMMAND} --build ${WORK_DIR}/library --config Release)
run(${CMAKE_COMMAND} --install ${WORK_DIR}/library --config Release --prefix ${WORK_DIR}/prefix)

file(COPY ${SOURCE_DIR}/examples/installed/CMakeLists.txt ${SOURCE_DIR}/examples/quickstart/tests.cpp
     DESTINATION ${WORK_DIR}/project)
run(${CMAKE_COMMAND} -S ${WORK_DIR}/project -B ${WORK_DIR}/build ${toolchain}
    -DCMAKE_PREFIX_PATH=${WORK_DIR}/prefix -DPIGEON_PULSE_VERSION=${VERSION})
run(${CMAKE_COMMAND} --build ${WORK_DIR}/build --config Release)
run(${CMAKE_CTEST_COMMAND} --test-dir ${WORK_DIR}/build -C Release --output-on-failure)
