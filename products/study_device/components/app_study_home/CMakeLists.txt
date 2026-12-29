idf_component_register(
    SRCS "app_study_home.cpp"
    INCLUDE_DIRS "."
    REQUIRES brookesia_core
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers)
