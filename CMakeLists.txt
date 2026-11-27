cmake_minimum_required(VERSION 4.3.1)

project(OverEngineered.Emex.Interop
    VERSION 0.1.0
    LANGUAGES C CXX
)

add_library(overengineered_emex_interop INTERFACE)

add_library(
    OverEngineered::Emex::Interop
    ALIAS overengineered_emex_interop
)

target_include_directories(overengineered_emex_interop
    INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
