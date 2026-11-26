cmake_minimum_required(VERSION 4.3.1)


if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(OverEngineered.Emex.Interop
        VERSION 0.1.0
        LANGUAGES C CXX
    )

    include(CTest)
endif()

# Header-only library
add_library(overengineered_emex_interop INTERFACE)

add_library(
    OverEngineered::Emex::Interop
    ALIAS overengineered_emex_interop
)

target_include_directories(overengineered_emex_interop
    INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

# Tests are only configured when this is the top-level project.
if(
    CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR
    AND BUILD_TESTING
)
    add_subdirectory(tests)
endif()
