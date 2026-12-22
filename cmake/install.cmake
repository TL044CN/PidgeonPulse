# Install rules. Each MAJOR.MINOR version has its own directories, so that versions can be installed side by side:
#
#   include/TernTest-4.5/            headers
#   lib/libTernTest.so.4.4.7         shared library (BUILD_SHARED_LIBS=ON)
#   lib/TernTest-4.5/                static libraries
#   lib/cmake/TernTest-4.5/          files for find_package(), tern_add_test() and tern_merge_reports()
#
# The zsh completion is the one exception. zsh loads one file with this name, so all versions share it and the
# version which was installed last wins:
#
#   share/zsh/site-functions/_tern
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(_suffix TernTest-${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR})
set(_include_dir ${CMAKE_INSTALL_INCLUDEDIR}/${_suffix})
set(_cmake_dir ${CMAKE_INSTALL_LIBDIR}/cmake/${_suffix})

set_target_properties(TernTestMain PROPERTIES EXPORT_NAME Main)
target_include_directories(TernTest PUBLIC $<INSTALL_INTERFACE:${_include_dir}>)

install(TARGETS TernTest TernTestMain
    EXPORT TernTestTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}/${_suffix}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY ${PROJECT_SOURCE_DIR}/include/ DESTINATION ${_include_dir})

install(EXPORT TernTestTargets
    FILE TernTestTargets.cmake
    NAMESPACE TernTest::
    DESTINATION ${_cmake_dir}
)
write_basic_package_version_file(
    ${PROJECT_BINARY_DIR}/TernTestConfigVersion.cmake
    COMPATIBILITY SameMinorVersion
)
install(FILES
    ${PROJECT_SOURCE_DIR}/cmake/TernTestConfig.cmake
    ${PROJECT_SOURCE_DIR}/cmake/TernAddTest.cmake
    ${PROJECT_SOURCE_DIR}/cmake/TernMergeReports.cmake
    ${PROJECT_BINARY_DIR}/TernTestConfigVersion.cmake
    DESTINATION ${_cmake_dir}
)

install(FILES ${PROJECT_SOURCE_DIR}/completions/_tern DESTINATION ${CMAKE_INSTALL_DATADIR}/zsh/site-functions)
