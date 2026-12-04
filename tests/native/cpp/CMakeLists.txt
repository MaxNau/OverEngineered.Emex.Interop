include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.18.0
)

FetchContent_MakeAvailable(googletest)

include(GoogleTest)

file(GLOB_RECURSE EMEX_CPP_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

add_executable(emex_interop_string_cpp_test
    ${EMEX_CPP_TEST_SOURCES}
)

target_link_libraries(emex_interop_string_cpp_test
    PRIVATE
        OverEngineered::Emex::Interop
        OverEngineered::Emex::Cpp::Strings
        GTest::gtest_main
)

set_target_properties(emex_interop_string_cpp_test PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

gtest_discover_tests(emex_interop_string_cpp_test)
