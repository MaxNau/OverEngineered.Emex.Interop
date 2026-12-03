add_custom_target(prepare_native_package
    COMMAND
        "${CMAKE_COMMAND}"
        "-DEMEX_SOURCE_DIR=${EMEX_ROOT_DIR}"
        "-DEMEX_PACKAGE_DIR=${EMEX_PACKAGE_DIR}"
        "-DEMEX_VERSION=${EMEX_VERSION}"
        -P "${EMEX_ROOT_DIR}/cmake/Package.cmake"
    VERBATIM
)
