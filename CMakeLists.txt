# SPDX-FileCopyrightText: 2026 James Baldwin
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" microfplib_version LIMIT_COUNT 1)
project(microfplib VERSION "${microfplib_version}" LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(microfplib INTERFACE)
add_library(microfplib::microfplib ALIAS microfplib)
target_compile_features(microfplib INTERFACE cxx_std_20)
target_include_directories(microfplib INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")

option(MICROFPLIB_BUILD_TESTS "Build microfplib tests" OFF)
if(MICROFPLIB_BUILD_TESTS)
    enable_testing()
    foreach(test IN ITEMS smoke binary_fixed arithmetic extended math)
        add_executable(microfplib_${test} tests/${test}.cpp)
        target_link_libraries(microfplib_${test} PRIVATE microfplib::microfplib)
        add_test(NAME microfplib_${test} COMMAND microfplib_${test})
    endforeach()
    target_compile_definitions(microfplib_smoke PRIVATE MICROFPLIB_TEST_VERSION="${PROJECT_VERSION}")
endif()

set(microfplib_package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/microfplib")
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/microfplib-config-version.cmake"
    COMPATIBILITY SameMajorVersion ARCH_INDEPENDENT)
configure_package_config_file(cmake/microfplib-config.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/microfplib-config.cmake"
    INSTALL_DESTINATION "${microfplib_package_dir}")
install(TARGETS microfplib EXPORT microfplib-targets)
install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(EXPORT microfplib-targets NAMESPACE microfplib:: DESTINATION "${microfplib_package_dir}")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/microfplib-config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/microfplib-config-version.cmake"
    DESTINATION "${microfplib_package_dir}")

install(FILES LICENSE NOTICE DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/microfplib")
