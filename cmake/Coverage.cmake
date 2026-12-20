if(NOT PIGEON_PULSE_BUILD_TESTS)
    message(FATAL_ERROR "PIGEON_PULSE_COVERAGE needs PIGEON_PULSE_BUILD_TESTS")
endif()

find_program(LCOV lcov REQUIRED)
find_program(GENHTML genhtml REQUIRED)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(flags --coverage)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    find_program(LLVM_COV llvm-cov REQUIRED)
    find_program(LLVM_PROFDATA llvm-profdata REQUIRED)
    set(flags -fprofile-instr-generate -fcoverage-mapping)
else()
    message(FATAL_ERROR "Coverage needs GCC or Clang")
endif()

target_compile_options(PigeonPulse PRIVATE ${flags})
target_link_options(PigeonPulse PUBLIC ${flags})

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_custom_target(coverage
        COMMAND ${LCOV} --zerocounters --directory .
        COMMAND $<TARGET_FILE:PigeonPulse_tests>
        COMMAND ${LCOV} --capture --directory . --base-directory ${PROJECT_SOURCE_DIR} --no-external
                --output-file coverage.info
        COMMAND ${GENHTML} coverage.info --output-directory out
        WORKING_DIRECTORY ${PROJECT_BINARY_DIR}
        DEPENDS PigeonPulse_tests
        VERBATIM
    )
else()
    add_custom_target(coverage
        COMMAND ${CMAKE_COMMAND} -E env LLVM_PROFILE_FILE=${PROJECT_BINARY_DIR}/coverage.profraw
                $<TARGET_FILE:PigeonPulse_tests>
        COMMAND ${LLVM_PROFDATA} merge -sparse coverage.profraw -o coverage.profdata
        COMMAND ${LLVM_COV} export -format=lcov $<TARGET_FILE:PigeonPulse_tests>
                -instr-profile=coverage.profdata > coverage.lcov
        COMMAND ${GENHTML} coverage.lcov --output-directory out
        WORKING_DIRECTORY ${PROJECT_BINARY_DIR}
        DEPENDS PigeonPulse_tests
        VERBATIM
    )
endif()
