include(FetchContent)

FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG v2.7.0
)

FetchContent_MakeAvailable(unity)

target_compile_options(unity PRIVATE
    $<$<C_COMPILER_ID:Clang>:-Wno-error>
)

file(GLOB_RECURSE EMEX_C_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.c"
)

add_executable(emex_interop_string_c_test
    ${EMEX_C_TEST_SOURCES}
)

target_link_libraries(emex_interop_string_c_test
    PRIVATE
        OverEngineered::Emex::Interop
        unity
)

set_target_properties(emex_interop_string_c_test PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

add_test(
    NAME emex_interop_string_c_test
    COMMAND emex_interop_string_c_test
)
