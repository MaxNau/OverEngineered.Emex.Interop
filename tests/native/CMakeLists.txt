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

add_subdirectory(c)
add_subdirectory(cpp)
