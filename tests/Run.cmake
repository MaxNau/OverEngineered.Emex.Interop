cmake_minimum_required(VERSION 4.3.1)

if(NOT DEFINED BUILD_DIR)
    message(FATAL_ERROR "BUILD_DIR must be specified.")
endif()

if(NOT DEFINED BUILD_CONFIG)
    message(FATAL_ERROR "BUILD_CONFIG must be specified.")
endif()

if(NOT DEFINED MODE)
    set(MODE "all")
endif()

set(VALID_MODES all native package)

if(NOT MODE IN_LIST VALID_MODES)
    message(FATAL_ERROR
        "Invalid MODE '${MODE}'. Expected: all, native, or package."
    )
endif()

function(build_target TARGET)
    execute_process(
        COMMAND
            "${CMAKE_COMMAND}"
            --build "${BUILD_DIR}"
            --config "${BUILD_CONFIG}"
            --target "${TARGET}"
            --parallel

        COMMAND_ERROR_IS_FATAL ANY
    )
endfunction()

function(test_target TARGET)
    execute_process(
        COMMAND
            "${CMAKE_COMMAND}"
            --build "${BUILD_DIR}"
            --config "${BUILD_CONFIG}"
            --target "${TARGET}"

        COMMAND_ERROR_IS_FATAL ANY
    )
endfunction()

if(MODE STREQUAL "all" OR MODE STREQUAL "native")
    message(STATUS "Building native tests")
    build_target(build_native_tests)

    message(STATUS "Running native tests")
    test_target(test_native)
endif()

if(MODE STREQUAL "all" OR MODE STREQUAL "package")
    message(STATUS "Building package smoke tests")
    build_target(build_package_smoke_tests)

    message(STATUS "Running package smoke tests")
    test_target(test_package_smoke)
endif()
