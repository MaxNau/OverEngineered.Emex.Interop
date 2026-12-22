cmake_minimum_required(VERSION 4.3.1)

project(EmexStringBenchmarks
    VERSION 1.0.0
    LANGUAGES CXX
)

if(NOT DEFINED EMEX_PACKAGE_DIR)
    message(FATAL_ERROR "EMEX_PACKAGE_DIR is required")
endif()

if(NOT EXISTS "${EMEX_PACKAGE_DIR}/cpp/CMakeLists.txt")
    message(FATAL_ERROR
        "C++ package not found: ${EMEX_PACKAGE_DIR}/cpp"
    )
endif()

add_subdirectory(
    "${EMEX_PACKAGE_DIR}/cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/emex-cpp"
)

include(FetchContent)

set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    google_benchmark
    GIT_REPOSITORY https://github.com/google/benchmark.git
    GIT_TAG v1.9.5
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(google_benchmark)

add_executable(emex_string_benchmarks
    strings/native_string_benchmarks.cpp
)

target_compile_features(emex_string_benchmarks PRIVATE cxx_std_23)

target_link_libraries(emex_string_benchmarks
    PRIVATE
        OverEngineered::Emex::Cpp::Strings
        benchmark::benchmark
        benchmark::benchmark_main
)
target_compile_options(emex_string_benchmarks PRIVATE
    $<$<CONFIG:Release>:/FAs>
)
