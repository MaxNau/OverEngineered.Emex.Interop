if(NOT DEFINED EMEX_SOURCE_DIR OR NOT DEFINED EMEX_PACKAGE_DIR)
    message(FATAL_ERROR
        "EMEX_SOURCE_DIR and EMEX_PACKAGE_DIR must be specified."
    )
endif()

file(REMOVE_RECURSE "${EMEX_PACKAGE_DIR}")
file(MAKE_DIRECTORY "${EMEX_PACKAGE_DIR}")

include("${CMAKE_CURRENT_LIST_DIR}/package/Abi.cmake")

foreach(FILE_NAME README.md LICENSE)
    if(EXISTS "${EMEX_SOURCE_DIR}/${FILE_NAME}")
        file(COPY
            "${EMEX_SOURCE_DIR}/${FILE_NAME}"
            DESTINATION "${EMEX_PACKAGE_DIR}"
        )
    endif()
endforeach()
