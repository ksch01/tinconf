cmake_minimum_required(VERSION 3.16)

project(tinconf
        VERSION 1.1.0
        LANGUAGES C
)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(tinconf INTERFACE)
add_library(tinconf::tinconf ALIAS tinconf)

target_include_directories(tinconf
        INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(tinconf INTERFACE c_std_99)

option(TINCONF_BUILD_EXAMPLES "Build tinconf examples" OFF)

if(TINCONF_BUILD_EXAMPLES)
    add_executable(tinconf_example examples/usage.c)
    target_link_libraries(tinconf_example PRIVATE tinconf)
endif()

include(CTest)

if(BUILD_TESTING)
    add_executable(tinconf_tests tests/test_tinconf.c)
    target_link_libraries(tinconf_tests PRIVATE tinconf)

    add_test(
            NAME tinconf_tests
            COMMAND tinconf_tests
    )
endif()

# Installation
install(
        TARGETS tinconf
        EXPORT tinconfTargets
)

install(
        DIRECTORY include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Export target
install(
        EXPORT tinconfTargets
        FILE tinconfTargets.cmake
        NAMESPACE tinconf::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tinconf
)

# Package configuration
configure_package_config_file(
        cmake/tinconfConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/tinconfConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tinconf
)

write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/tinconfConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
)

install(
        FILES
        ${CMAKE_CURRENT_BINARY_DIR}/tinconfConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/tinconfConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tinconf
)
