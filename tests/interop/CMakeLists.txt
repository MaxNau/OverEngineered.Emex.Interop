cmake_minimum_required(VERSION 3.20)

project(EmexInteropTestFixtures LANGUAGES CXX)

get_filename_component(EMEX_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)

add_library(emex_interop_test_fixtures SHARED
    native_contract_catalog.cpp
    owned_person_fixture.cpp
    person_contract_fixture.cpp
)

target_include_directories(emex_interop_test_fixtures
    PRIVATE
        "${EMEX_ROOT_DIR}/include"
        "${EMEX_ROOT_DIR}/src/bindings/cpp/strings/include"
        "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_compile_definitions(emex_interop_test_fixtures
    PRIVATE
        EMEX_TEST_FIXTURES_EXPORTS
)

set_target_properties(emex_interop_test_fixtures PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

foreach(configuration DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set_target_properties(emex_interop_test_fixtures PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${configuration} "${CMAKE_BINARY_DIR}/bin"
        LIBRARY_OUTPUT_DIRECTORY_${configuration} "${CMAKE_BINARY_DIR}/bin"
    )
endforeach()
