cmake_minimum_required(VERSION 4.3.1)

project(EmexInteropCppPackageSmokeTest
    LANGUAGES CXX
)

include(CTest)
include(FetchContent)

if(NOT DEFINED EMEX_PACKAGE_DIR)
    message(FATAL_ERROR "EMEX_PACKAGE_DIR must be specified.")
endif()

FetchContent_Declare(
    EmexInteropCpp
    SOURCE_DIR "${EMEX_PACKAGE_DIR}/cpp"
)

FetchContent_MakeAvailable(EmexInteropCpp)

add_executable(cpp_package_smoke_test
    main.cpp
)

target_link_libraries(cpp_package_smoke_test
    PRIVATE
        OverEngineered::Emex::Cpp::Strings
)

set_target_properties(cpp_package_smoke_test PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

add_executable(cpp_package_contents_test
    package_contents_test.cpp
)

set_target_properties(cpp_package_contents_test PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

if(BUILD_TESTING)
    add_test(
        NAME cpp_package_smoke_test
        COMMAND cpp_package_smoke_test
    )

    add_test(
        NAME cpp_package_contents
        COMMAND cpp_package_contents_test "${EMEX_PACKAGE_DIR}/cpp"
    )
endif()
