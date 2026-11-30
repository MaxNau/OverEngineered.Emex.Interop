cmake_minimum_required(VERSION 4.3.1)

project(OverEngineered.Emex.Interop.Orchestrator
    LANGUAGES C CXX
)

include(ExternalProject)

if(POLICY CMP0225)
    cmake_policy(SET CMP0225 NEW)
endif()

get_filename_component(
    EMEX_ROOT_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../.."
    ABSOLUTE
)

set(EMEX_PACKAGE_DIR "${PROJECT_BINARY_DIR}/package")
set(NATIVE_BINARY_DIR "${PROJECT_BINARY_DIR}/native")
set(SMOKE_BINARY_DIR "${PROJECT_BINARY_DIR}/package-smoke-test")
set(INTEROP_FIXTURE_BINARY_DIR "${PROJECT_BINARY_DIR}/interop-test-fixtures")

# Common arguments

get_property(
    EMEX_MULTI_CONFIG
    GLOBAL
    PROPERTY GENERATOR_IS_MULTI_CONFIG
)

set(EMEX_COMMON_ARGS
    "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
    "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
)

if(NOT EMEX_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE STREQUAL "")
    list(APPEND EMEX_COMMON_ARGS
        "-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
    )
endif()

# Package

add_custom_target(prepare_native_package
    COMMAND
        "${CMAKE_COMMAND}"
        "-DEMEX_SOURCE_DIR=${EMEX_ROOT_DIR}"
        "-DEMEX_PACKAGE_DIR=${EMEX_PACKAGE_DIR}"
        -P "${EMEX_ROOT_DIR}/cmake/Package.cmake"
    VERBATIM
)

# Native tests

ExternalProject_Add(build_native_tests
    EXCLUDE_FROM_ALL TRUE

    SOURCE_DIR "${EMEX_ROOT_DIR}/tests/native"
    BINARY_DIR "${NATIVE_BINARY_DIR}"

    CMAKE_GENERATOR "${CMAKE_GENERATOR}"

    CMAKE_ARGS
        ${EMEX_COMMON_ARGS}
        "-DEMEX_LIBRARY_DIR=${EMEX_ROOT_DIR}"

    BUILD_ALWAYS TRUE

    INSTALL_COMMAND ""
)

add_custom_target(run_native_tests
    COMMAND
        "${CMAKE_CTEST_COMMAND}"
        --test-dir "${NATIVE_BINARY_DIR}"
        --build-config "$<CONFIG>"
        --output-on-failure
        --no-tests=error
    USES_TERMINAL
    VERBATIM
)

add_dependencies(run_native_tests build_native_tests)

# Managed interop test fixture

ExternalProject_Add(build_interop_test_fixtures
    EXCLUDE_FROM_ALL TRUE

    SOURCE_DIR "${EMEX_ROOT_DIR}/tests/interop"
    BINARY_DIR "${INTEROP_FIXTURE_BINARY_DIR}"

    CMAKE_GENERATOR "${CMAKE_GENERATOR}"

    CMAKE_ARGS
        ${EMEX_COMMON_ARGS}

    BUILD_ALWAYS TRUE

    INSTALL_COMMAND ""
)

# Package smoke tests

ExternalProject_Add(build_package_smoke_tests
    EXCLUDE_FROM_ALL TRUE
    DEPENDS prepare_native_package

    SOURCE_DIR "${EMEX_ROOT_DIR}/tests/native/package"
    BINARY_DIR "${SMOKE_BINARY_DIR}"

    CMAKE_GENERATOR "${CMAKE_GENERATOR}"

    CMAKE_ARGS
        ${EMEX_COMMON_ARGS}
        "-DEMEX_PACKAGE_DIR=${EMEX_PACKAGE_DIR}"

    BUILD_ALWAYS TRUE

    INSTALL_COMMAND ""
)

add_custom_target(run_package_smoke_tests
    COMMAND
        "${CMAKE_CTEST_COMMAND}"
        --test-dir "${SMOKE_BINARY_DIR}"
        --build-config "$<CONFIG>"
        --output-on-failure
        --no-tests=error
    USES_TERMINAL
    VERBATIM
)

add_dependencies(run_package_smoke_tests build_package_smoke_tests)

# Build, package and test everything

add_custom_target(build_package_and_test)

add_dependencies(
    build_package_and_test
    run_native_tests
    run_package_smoke_tests
    build_interop_test_fixtures
)
