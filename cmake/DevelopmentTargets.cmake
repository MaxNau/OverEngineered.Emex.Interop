add_custom_target(prepare_native_package
    COMMAND
        "${CMAKE_COMMAND}"
        "-DEMEX_SOURCE_DIR=${CMAKE_CURRENT_LIST_DIR}/.."
        "-DEMEX_PACKAGE_DIR=${CMAKE_CURRENT_LIST_DIR}/../artifacts/native/package"
        "-DEMEX_VERSION=${EMEX_VERSION}"
        -P "${CMAKE_CURRENT_LIST_DIR}/Package.cmake"
    COMMENT "Preparing native distribution package"
    VERBATIM
)
