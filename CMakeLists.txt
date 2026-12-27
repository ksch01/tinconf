cmake_minimum_required(VERSION 3.16)

project(tinconf
        VERSION 1.0.0
        LANGUAGES C
)

add_library(tinconf INTERFACE)

target_include_directories(tinconf
        INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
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
