set(EMEX_C_PACKAGE_DIR "${EMEX_PACKAGE_DIR}/c")

file(MAKE_DIRECTORY "${EMEX_C_PACKAGE_DIR}")

file(COPY
    "${EMEX_SOURCE_DIR}/src/bindings/c/CMakeLists.txt"
    "${EMEX_SOURCE_DIR}/src/bindings/c/Targets.cmake"
    "${EMEX_SOURCE_DIR}/VERSION"
    DESTINATION "${EMEX_C_PACKAGE_DIR}"
)

file(COPY
    "${EMEX_SOURCE_DIR}/include/"
    DESTINATION "${EMEX_C_PACKAGE_DIR}/include"
)

file(COPY
    "${EMEX_SOURCE_DIR}/src/bindings/c/README.md"
    DESTINATION "${EMEX_C_PACKAGE_DIR}"
)
