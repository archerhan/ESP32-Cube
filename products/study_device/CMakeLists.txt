cmake_minimum_required(VERSION 3.16)

set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")

# Reuse the vendor-validated Brookesia core without modifying its source.
set(EXTRA_COMPONENT_DIRS
    "${REPO_ROOT}/examples/esp-idf/03_esp-brookesia/components/brookesia_core"
    "${CMAKE_CURRENT_LIST_DIR}/components"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

add_compile_options(
    "$<$<AND:$<COMPILE_LANG_AND_ID:CXX,GNU>,$<VERSION_GREATER_EQUAL:$<CXX_COMPILER_VERSION>,15.0>>:-Wno-error=deprecated-variadic-comma-omission>"
)

project(esp32_cube_study)

# Brookesia is outside this project directory. Keep its log paths stable.
idf_component_get_property(core_dir brookesia_core COMPONENT_DIR)
idf_component_get_property(core_target brookesia_core COMPONENT_LIB)
target_compile_options(${core_target} PRIVATE "-fmacro-prefix-map=${core_dir}=brookesia_core")

# Match the standalone Brookesia example's LVGL warning policy.
idf_build_get_property(build_components BUILD_COMPONENTS)
foreach(component IN LISTS build_components)
    if(component MATCHES "lvgl")
        idf_component_get_property(lvgl_target ${component} COMPONENT_LIB)
        target_compile_options(${lvgl_target} PUBLIC "-Wno-attributes")
        break()
    endif()
endforeach()
