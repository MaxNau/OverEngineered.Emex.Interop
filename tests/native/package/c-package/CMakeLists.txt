cmake_minimum_required(VERSION 4.3.1)

project(EmexInteropPackageSmokeTest
    LANGUAGES C CXX
)

include(CTest)

include(FetchContent)

if(NOT DEFINED EMEX_PACKAGE_DIR)
    message(FATAL_ERROR "EMEX_PACKAGE_DIR must be specified.")
endif()

FetchContent_Declare(
    EmexInterop
    SOURCE_DIR "${EMEX_PACKAGE_DIR}/c"
)

FetchContent_MakeAvailable(EmexInterop)

add_executable(package_smoke_test_c
    main.c
)

target_link_libraries(
    package_smoke_test_c
    PRIVATE
        OverEngineered::Emex::Interop
)

set_target_properties(package_smoke_test_c PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

add_executable(package_smoke_test_cpp
    main.cpp
)

target_link_libraries(
    package_smoke_test_cpp
    PRIVATE
        OverEngineered::Emex::Interop
)

set_target_properties(package_smoke_test_cpp PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

add_executable(c_package_contents_test
    package_contents_test.cpp
)

set_target_properties(c_package_contents_test PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

if(BUILD_TESTING)
    add_test(
        NAME package_smoke_test_c
        COMMAND package_smoke_test_c
    )

    add_test(
        NAME package_smoke_test_cpp
        COMMAND package_smoke_test_cpp
    )

    add_test(
        NAME c_package_contents
        COMMAND c_package_contents_test "${EMEX_PACKAGE_DIR}/c"
    )
endif()
