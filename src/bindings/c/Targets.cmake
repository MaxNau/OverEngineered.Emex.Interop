add_library(overengineered_emex_interop INTERFACE)

add_library(
    OverEngineered::Emex::Interop
    ALIAS overengineered_emex_interop
)

target_include_directories(overengineered_emex_interop
    INTERFACE
        "${EMEX_C_INCLUDE_DIR}"
)
