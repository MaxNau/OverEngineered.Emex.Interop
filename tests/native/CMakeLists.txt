cmake_minimum_required(VERSION 4.3.1)

project(OverEngineered.Emex.Interop.Tests
    LANGUAGES C CXX
)

enable_testing()

if(NOT DEFINED EMEX_LIBRARY_DIR)
    message(FATAL_ERROR "EMEX_LIBRARY_DIR must be specified.")
endif()

add_subdirectory(
    "${EMEX_LIBRARY_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/library"
)

include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.18.0
)

FetchContent_MakeAvailable(googletest)

include(GoogleTest)

# Native C11 test
add_executable(emex_interop_string_c_test
    utf8-string/string_c_test.c
)

target_link_libraries(emex_interop_string_c_test
    PRIVATE
        OverEngineered::Emex::Interop
)

set_target_properties(emex_interop_string_c_test PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# Native C++23 tests
add_executable(emex_interop_string_cpp_test
    utf8-string/string_cpp_test.cpp
)

target_link_libraries(emex_interop_string_cpp_test
    PRIVATE
        OverEngineered::Emex::Interop
        GTest::gtest_main
)

set_target_properties(emex_interop_string_cpp_test PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

gtest_discover_tests(emex_interop_string_cpp_test)

# CTest registration
add_test(
    NAME emex_interop_string_c_test
    COMMAND emex_interop_string_c_test
)
