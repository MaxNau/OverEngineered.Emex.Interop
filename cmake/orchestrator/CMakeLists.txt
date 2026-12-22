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
set(INTEROP_FIXTURE_BINARY_DIR "${EMEX_ROOT_DIR}/artifacts/interop-test-fixtures")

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

# Build groups

include("${CMAKE_CURRENT_LIST_DIR}/Packaging.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/NativeTests.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/InteropFixtures.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/CPackageSmokeTests.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/CppPackageSmokeTests.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/Benchmarks.cmake")

# Build, package and test everything

add_custom_target(build_package_and_test)

add_dependencies(
    build_package_and_test
    run_native_tests
    run_package_smoke_tests
    run_cpp_package_smoke_tests
    build_interop_test_fixtures
)
