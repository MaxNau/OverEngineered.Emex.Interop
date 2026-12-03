if(NOT DEFINED EMEX_SOURCE_DIR OR NOT DEFINED EMEX_PACKAGE_DIR OR NOT DEFINED EMEX_VERSION)
    message(FATAL_ERROR
        "EMEX_SOURCE_DIR, EMEX_PACKAGE_DIR, and EMEX_VERSION must be specified."
    )
endif()

file(REMOVE_RECURSE "${EMEX_PACKAGE_DIR}")
file(MAKE_DIRECTORY "${EMEX_PACKAGE_DIR}")

include("${CMAKE_CURRENT_LIST_DIR}/package/CBinding.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/package/CppBinding.cmake")

foreach(FILE_NAME README.md LICENSE)
    if(EXISTS "${EMEX_SOURCE_DIR}/${FILE_NAME}")
        file(COPY
            "${EMEX_SOURCE_DIR}/${FILE_NAME}"
            DESTINATION "${EMEX_PACKAGE_DIR}"
        )
    endif()
endforeach()
