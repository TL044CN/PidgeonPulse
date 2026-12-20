# Install rules. Each MAJOR.MINOR version has its own directories, so that versions can be installed side by side:
#
#   include/PigeonPulse-4.1/            headers
#   lib/libPigeonPulse.so.4.1.7         shared library (BUILD_SHARED_LIBS=ON)
#   lib/PigeonPulse-4.1/                static libraries
#   lib/cmake/PigeonPulse-4.1/          files for find_package()
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(_suffix PigeonPulse-${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR})
set(_include_dir ${CMAKE_INSTALL_INCLUDEDIR}/${_suffix})
set(_cmake_dir ${CMAKE_INSTALL_LIBDIR}/cmake/${_suffix})

set_target_properties(PigeonPulseMain PROPERTIES EXPORT_NAME Main)
target_include_directories(PigeonPulse PUBLIC $<INSTALL_INTERFACE:${_include_dir}>)

install(TARGETS PigeonPulse PigeonPulseMain
    EXPORT PigeonPulseTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}/${_suffix}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY ${PROJECT_SOURCE_DIR}/include/ DESTINATION ${_include_dir})

# There are no dependencies, so the exported targets are the whole package configuration
install(EXPORT PigeonPulseTargets
    FILE PigeonPulseConfig.cmake
    NAMESPACE PigeonPulse::
    DESTINATION ${_cmake_dir}
)
write_basic_package_version_file(
    ${PROJECT_BINARY_DIR}/PigeonPulseConfigVersion.cmake
    COMPATIBILITY SameMinorVersion
)
install(FILES ${PROJECT_BINARY_DIR}/PigeonPulseConfigVersion.cmake DESTINATION ${_cmake_dir})
