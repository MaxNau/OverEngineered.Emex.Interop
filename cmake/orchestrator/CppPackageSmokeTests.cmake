include(ExternalProject)

set(CPP_SMOKE_BINARY_DIR
    "${PROJECT_BINARY_DIR}/cpp-package-smoke-test"
)

ExternalProject_Add(build_cpp_package_smoke_test
    SOURCE_DIR
        "${EMEX_ROOT_DIR}/tests/native/package/cpp-package"

    BINARY_DIR
        "${CPP_SMOKE_BINARY_DIR}"

    CMAKE_GENERATOR
        "${CMAKE_GENERATOR}"

    CMAKE_ARGS
        ${EMEX_COMMON_ARGS}
        "-DEMEX_PACKAGE_DIR=${EMEX_PACKAGE_DIR}"

    BUILD_COMMAND
        "${CMAKE_COMMAND}" --build <BINARY_DIR> --config $<CONFIG>

    TEST_COMMAND
        "${CMAKE_CTEST_COMMAND}"
        --test-dir <BINARY_DIR>
        -C $<CONFIG>
        --output-on-failure

    INSTALL_COMMAND ""
)

add_dependencies(
    build_cpp_package_smoke_test
    prepare_native_package
)

add_custom_target(run_cpp_package_smoke_tests)

add_dependencies(
    run_cpp_package_smoke_tests
    build_cpp_package_smoke_test
)
