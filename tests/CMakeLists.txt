cmake_minimum_required(VERSION 4.3.1)

include(ExternalProject)

if(POLICY CMP0225)
    cmake_policy(SET CMP0225 NEW)
endif()

# Prepare the distributable package before configuring the consumer.
set(EMEX_PACKAGE_DIR
    "${CMAKE_CURRENT_BINARY_DIR}/artifacts/package"
)

execute_process(
    COMMAND
        "${CMAKE_COMMAND}"
        "-DEMEX_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
        "-DEMEX_PACKAGE_DIR=${EMEX_PACKAGE_DIR}"
        -P "${PROJECT_SOURCE_DIR}/cmake/Package.cmake"
    RESULT_VARIABLE PACKAGE_RESULT
)

if(NOT PACKAGE_RESULT EQUAL 0)
    message(FATAL_ERROR "Failed to prepare the package smoke-test input.")
endif()

# Native C11 test
add_executable(emex_interop_string_c_test
    native/string_c_test.c
)

target_link_libraries(emex_interop_string_c_test
    PRIVATE
        OverEngineered::Emex::Interop
)

set_target_properties(emex_interop_string_c_test PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# Native C++23 test
add_executable(emex_interop_string_cpp_test
    native/string_cpp_test.cpp
)

target_link_libraries(emex_interop_string_cpp_test
    PRIVATE
        OverEngineered::Emex::Interop
)

set_target_properties(emex_interop_string_cpp_test PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

# Native test artifacts
set_target_properties(
    emex_interop_string_c_test
    emex_interop_string_cpp_test
    PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY
            "${CMAKE_CURRENT_BINARY_DIR}/artifacts/native/$<CONFIG>"
)

# Register native tests
add_test(
    NAME emex_interop_string_c_test
    COMMAND $<TARGET_FILE:emex_interop_string_c_test>
)

add_test(
    NAME emex_interop_string_cpp_test
    COMMAND $<TARGET_FILE:emex_interop_string_cpp_test>
)

# Configure and build the packaged consumer.
# Test execution is handled separately.
ExternalProject_Add(package_smoke_test_build
    EXCLUDE_FROM_ALL

    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/native/package"
    BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/package-smoke-test"

    CMAKE_GENERATOR "${CMAKE_GENERATOR}"

    CMAKE_ARGS
        "-DEMEX_PACKAGE_DIR=${EMEX_PACKAGE_DIR}"

    INSTALL_COMMAND ""
)

# Build targets
add_custom_target(build_native_tests
    DEPENDS
        emex_interop_string_c_test
        emex_interop_string_cpp_test
)

add_custom_target(build_package_smoke_tests
    DEPENDS
        package_smoke_test_build
)


# Test-only targets
add_custom_target(test_native
    COMMAND
        "${CMAKE_CTEST_COMMAND}"
        --test-dir "${CMAKE_CURRENT_BINARY_DIR}"
        --build-config "$<CONFIG>"
        --output-on-failure

    USES_TERMINAL
    VERBATIM
)

add_custom_target(test_package_smoke
    COMMAND
        "${CMAKE_CTEST_COMMAND}"
        --test-dir "${CMAKE_CURRENT_BINARY_DIR}/package-smoke-test"
        --build-config "$<CONFIG>"
        --output-on-failure

    USES_TERMINAL
    VERBATIM
)

# Local orchestration targets
include("${CMAKE_CURRENT_LIST_DIR}/Local.cmake")
