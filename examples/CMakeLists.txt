# The programs which the guides show. They are tests, so that the guides stay correct.
foreach(example IN ITEMS fixtures classes assertions)
    add_executable(PigeonPulse_example_${example} ${example}.cpp)
    target_link_libraries(PigeonPulse_example_${example} PRIVATE PigeonPulse::Main)
    add_test(NAME example_${example} COMMAND PigeonPulse_example_${example})
endforeach()

add_executable(PigeonPulse_example_custom_main custom_main.cpp)
target_link_libraries(PigeonPulse_example_custom_main PRIVATE PigeonPulse::PigeonPulse)
add_test(NAME example_custom_main COMMAND PigeonPulse_example_custom_main)

add_executable(PigeonPulse_example_runner_main runner_main.cpp)
target_link_libraries(PigeonPulse_example_runner_main PRIVATE PigeonPulse::PigeonPulse)
pigeon_pulse_add_test(NAME example_runner_main COMMAND PigeonPulse_example_runner_main --filter service.*)

# The report in the guide has to be the report which this program prints
add_executable(PigeonPulse_example_failing failing.cpp)
target_link_libraries(PigeonPulse_example_failing PRIVATE PigeonPulse::Main)
add_test(NAME example_report
    COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:PigeonPulse_example_failing>
            -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/failing_report.txt
            -DEXPECTED_VERBOSE=${CMAKE_CURRENT_SOURCE_DIR}/failing_report_verbose.txt
            -DEXPECTED_XML=${CMAKE_CURRENT_SOURCE_DIR}/failing_report.xml
            -DXML=${CMAKE_CURRENT_BINARY_DIR}/failing_report.xml -P ${CMAKE_CURRENT_SOURCE_DIR}/check_report.cmake
)

add_test(NAME readme_examples
    COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${PROJECT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/check_readme.cmake
)

# Build the quick start project the way a user does
add_test(NAME example_quickstart
    COMMAND ${CMAKE_CTEST_COMMAND}
            --build-and-test ${CMAKE_CURRENT_SOURCE_DIR}/quickstart ${CMAKE_CURRENT_BINARY_DIR}/quickstart
            --build-generator ${CMAKE_GENERATOR}
            --build-options -DPIGEON_PULSE_DIR=${PROJECT_SOURCE_DIR} -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
                            "-DCMAKE_CXX_FLAGS=${CMAKE_CXX_FLAGS}" "-DCMAKE_EXE_LINKER_FLAGS=${CMAKE_EXE_LINKER_FLAGS}"
            --test-command ${CMAKE_CTEST_COMMAND} --output-on-failure
)

# Install as a static and as a shared library, and use the installed package
foreach(kind IN ITEMS static shared)
    string(COMPARE EQUAL ${kind} shared is_shared)
    add_test(NAME install_${kind}
        COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${PROJECT_SOURCE_DIR} -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/install_${kind}
                -DSHARED=${is_shared} -DVERSION=${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
                -DGENERATOR=${CMAKE_GENERATOR} -DCOMPILER=${CMAKE_CXX_COMPILER} "-DFLAGS=${CMAKE_CXX_FLAGS}"
                "-DLINKER_FLAGS=${CMAKE_EXE_LINKER_FLAGS}" -P ${CMAKE_CURRENT_SOURCE_DIR}/check_install.cmake
    )
endforeach()
