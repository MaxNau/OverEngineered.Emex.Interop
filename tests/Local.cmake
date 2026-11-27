# Run native tests locally.
# Build prerequisites are handled by target dependencies.

add_custom_target(run_native_tests
    COMMAND
        "${CMAKE_CTEST_COMMAND}"
        --test-dir "${CMAKE_CURRENT_BINARY_DIR}"
        --build-config "$<CONFIG>"
        --output-on-failure

    USES_TERMINAL
    VERBATIM
)

add_dependencies(run_native_tests
    build_native_tests
)

# Run package smoke tests locally.
# Build prerequisites are handled by target dependencies.
add_custom_target(run_package_smoke_tests
    COMMAND
        "${CMAKE_CTEST_COMMAND}"
        --test-dir "${CMAKE_CURRENT_BINARY_DIR}/package-smoke-test"
        --build-config "$<CONFIG>"
        --output-on-failure

    USES_TERMINAL
    VERBATIM
)

add_dependencies(run_package_smoke_tests
    build_package_smoke_tests
)

# Run all tests locally.
add_custom_target(run_tests)

add_dependencies(run_tests
    run_native_tests
    run_package_smoke_tests
)
