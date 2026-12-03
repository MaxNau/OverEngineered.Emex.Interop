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
