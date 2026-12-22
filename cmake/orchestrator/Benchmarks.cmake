cmake_minimum_required(VERSION 4.3.1)

include(ExternalProject)

set(
    BENCHMARK_BINARY_DIR
    "${PROJECT_BINARY_DIR}/benchmarks"
)

ExternalProject_Add(build_string_benchmarks
    EXCLUDE_FROM_ALL TRUE

    SOURCE_DIR
        "${EMEX_ROOT_DIR}/tests/benchmarks"

    BINARY_DIR
        "${BENCHMARK_BINARY_DIR}"

    CMAKE_GENERATOR
        "${CMAKE_GENERATOR}"

    CMAKE_ARGS
        ${EMEX_COMMON_ARGS}
        "-DEMEX_PACKAGE_DIR=${EMEX_PACKAGE_DIR}"

    DEPENDS
        prepare_native_package

    BUILD_ALWAYS TRUE

    INSTALL_COMMAND ""
)

add_custom_target(run_string_benchmarks
    COMMAND
        "${BENCHMARK_BINARY_DIR}/emex_string_benchmarks.exe"

    DEPENDS
        build_string_benchmarks

    WORKING_DIRECTORY
        "${BENCHMARK_BINARY_DIR}"

    USES_TERMINAL
    VERBATIM
)
