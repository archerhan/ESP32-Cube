idf_component_register(
    SRCS
        "../../../examples/esp-idf/common/example_display.c"
        "main.cpp"
    INCLUDE_DIRS
        "../../../examples/esp-idf/common"
        "."
    REQUIRES
        app_study_home
        brookesia_core
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers)
