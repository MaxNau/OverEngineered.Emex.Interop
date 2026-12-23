cmake_minimum_required(VERSION 4.3.1)

file(STRINGS
    "${CMAKE_CURRENT_SOURCE_DIR}/VERSION"
    EMEX_VERSION
)

project(OverEngineered.Emex.Interop
    VERSION "${EMEX_VERSION}"
    LANGUAGES C CXX
)

enable_testing()

set(EMEX_C_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")
set(EMEX_CPP_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/bindings/cpp/strings/include")
set(EMEX_ABI_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

include(src/bindings/c/Targets.cmake)
include(src/bindings/cpp/Targets.cmake)
