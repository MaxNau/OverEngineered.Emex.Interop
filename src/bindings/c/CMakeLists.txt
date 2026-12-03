cmake_minimum_required(VERSION 4.3.1)

file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/VERSION" EMEX_VERSION)

project(OverEngineered.Emex.Interop.C
    VERSION "${EMEX_VERSION}"
    LANGUAGES C
)

set(EMEX_C_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/include")
include("${CMAKE_CURRENT_LIST_DIR}/Targets.cmake")
