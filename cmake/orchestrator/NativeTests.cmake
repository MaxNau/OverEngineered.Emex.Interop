add_subdirectory(
    "${EMEX_ROOT_DIR}/tests/native"
    "${NATIVE_BINARY_DIR}"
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

add_dependencies(
    run_native_tests
    emex_interop_string_c_test
    emex_interop_string_cpp_test
)
