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
