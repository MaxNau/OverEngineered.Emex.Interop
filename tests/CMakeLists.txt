# C11 test
add_executable(emex_interop_string_c_test
    native/string_c_test.c
)

target_link_libraries(emex_interop_string_c_test
    PRIVATE OverEngineered::Emex::Interop
)

set_target_properties(emex_interop_string_c_test PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# C++23 test
add_executable(emex_interop_string_cpp_test
    native/string_cpp_test.cpp
)

target_link_libraries(emex_interop_string_cpp_test
    PRIVATE OverEngineered::Emex::Interop
)

set_target_properties(emex_interop_string_cpp_test PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

# Native test artifacts
set_target_properties(
    emex_interop_string_c_test
    emex_interop_string_cpp_test
    PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY
            "${PROJECT_SOURCE_DIR}/artifacts/native/$<CONFIG>"
)

# Register tests
add_test(
    NAME emex_interop_string_c_test
    COMMAND $<TARGET_FILE:emex_interop_string_c_test>
)

add_test(
    NAME emex_interop_string_cpp_test
    COMMAND $<TARGET_FILE:emex_interop_string_cpp_test>
)
