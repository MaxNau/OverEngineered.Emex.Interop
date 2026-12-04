# Package smoke tests

ExternalProject_Add(build_package_smoke_tests
    EXCLUDE_FROM_ALL TRUE
    DEPENDS prepare_native_package

    SOURCE_DIR "${EMEX_ROOT_DIR}/tests/native/package/c-package"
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
