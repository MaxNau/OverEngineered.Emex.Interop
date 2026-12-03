add_library(overengineered_emex_cpp_strings INTERFACE)

add_library(
    OverEngineered::Emex::Cpp::Strings
    ALIAS overengineered_emex_cpp_strings
)

target_compile_features(overengineered_emex_cpp_strings
    INTERFACE
        cxx_std_23
)

target_include_directories(overengineered_emex_cpp_strings
    INTERFACE
        "${EMEX_CPP_INCLUDE_DIR}"
        "${EMEX_ABI_INCLUDE_DIR}"
)
