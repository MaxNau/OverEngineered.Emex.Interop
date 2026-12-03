cmake_minimum_required(VERSION 4.3.1)

file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/VERSION" EMEX_VERSION)

project(OverEngineered.Emex.Interop.Cpp
    VERSION "${EMEX_VERSION}"
    LANGUAGES CXX
)

set(EMEX_CPP_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/include")
set(EMEX_ABI_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/include")
include("${CMAKE_CURRENT_LIST_DIR}/Targets.cmake")
