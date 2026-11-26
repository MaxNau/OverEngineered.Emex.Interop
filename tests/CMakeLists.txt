cmake_minimum_required(VERSION 4.3.1)

include(ExternalProject)

if(POLICY CMP0225)
    cmake_policy(SET CMP0225 NEW)
endif()

# Prepare the distributable package before configuring the consumer.
set(EMEX_PACKAGE_DIR "${CMAKE_CURRENT_BINARY_DIR}/artifacts/package")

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

# C11 test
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

# C++23 test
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

# Register tests
add_test(
    NAME emex_interop_string_c_test
    COMMAND $<TARGET_FILE:emex_interop_string_c_test>
)

add_test(
    NAME emex_interop_string_cpp_test
    COMMAND $<TARGET_FILE:emex_interop_string_cpp_test>
)

# Package consumer smoke tests
ExternalProject_Add(package_smoke_test
    EXCLUDE_FROM_ALL

    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/native/package"
    BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/package-smoke-test"

    CMAKE_GENERATOR "${CMAKE_GENERATOR}"

    CMAKE_ARGS
        "-DEMEX_PACKAGE_DIR=${EMEX_PACKAGE_DIR}"

    INSTALL_COMMAND ""

    TEST_COMMAND
        "${CMAKE_CTEST_COMMAND}"
        --output-on-failure
        -C "$<CONFIG>"
)
