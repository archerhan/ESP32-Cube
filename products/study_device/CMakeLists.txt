cmake_minimum_required(VERSION 3.16)

set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")
set(FACTORY_COMPONENTS "${REPO_ROOT}/examples/factory/components")

# Reuse the vendor-validated Brookesia core and only the factory components
# required by the selected official applications. Their source stays untouched.
set(EXTRA_COMPONENT_DIRS
    "${REPO_ROOT}/examples/esp-idf/03_esp-brookesia/components/brookesia_core"
    "${CMAKE_CURRENT_LIST_DIR}/components"
    "${FACTORY_COMPONENTS}/Pomodoro"
    "${FACTORY_COMPONENTS}/Settings"
    "${FACTORY_COMPONENTS}/XiaozhiApp"
    "${FACTORY_COMPONENTS}/factory_io"
    "${FACTORY_COMPONENTS}/audio_session"
    "${FACTORY_COMPONENTS}/rtc_service"
    "${FACTORY_COMPONENTS}/storage_service"
    "${FACTORY_COMPONENTS}/usb_storage"
    "${FACTORY_COMPONENTS}/system_status"
    "${FACTORY_COMPONENTS}/chat_history"
    "${FACTORY_COMPONENTS}/app_fonts"
    "${FACTORY_COMPONENTS}/json"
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

# mcp-c-sdk 2.0.1 uses bounded strncpy calls that GCC 14+ cannot prove are
# terminated. Relax this warning only for the managed component target.
if(TARGET __idf_espressif__mcp-c-sdk AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(__idf_espressif__mcp-c-sdk PRIVATE -Wno-error=stringop-truncation)
endif()

# esp-boost 0.3.x Proto sources require C++23 on the IDF 6.1 compiler.
if(TARGET __idf_espressif__esp-boost)
    target_compile_options(__idf_espressif__esp-boost PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:-std=gnu++23>"
    )
endif()

# Generate the official XiaoZhi expression pack and flash it to the product's
# dedicated data partition named "factory". The official emote_face.c looks up
# that exact partition label; it is data here, not a legacy factory app slot.
set(emote_generator "${FACTORY_COMPONENTS}/XiaozhiApp/assets/generate_emotes.py")
set(emote_dir "${CMAKE_BINARY_DIR}/xiaozhi_emotes")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${emote_generator}")
idf_build_get_property(python_exe PYTHON)
execute_process(
    COMMAND "${python_exe}" "${emote_generator}" "${emote_dir}"
    RESULT_VARIABLE emote_result
)
if(NOT emote_result EQUAL 0)
    message(FATAL_ERROR "Cannot generate the XiaoZhi expression pack")
endif()
spiffs_create_partition_assets(factory "${emote_dir}"
    FLASH_IN_PROJECT
    COPY_PREBUILT_BIN "${emote_dir}/emote_assets.bin"
)

# Build the product's internal SPIFFS image with the official Chinese fonts and
# activation prompt sounds. Music and other unrelated demo media are omitted.
set(STORAGE_STAGING_DIR "${CMAKE_BINARY_DIR}/storage_spiffs")
set(STORAGE_STAMP "${CMAKE_BINARY_DIR}/storage_spiffs.stamp")
set(XIAOZHI_FONTS_DIR "")
foreach(component IN LISTS build_components)
    if(component MATCHES "xiaozhi-fonts")
        idf_component_get_property(XIAOZHI_FONTS_DIR ${component} COMPONENT_DIR)
        break()
    endif()
endforeach()
if(NOT XIAOZHI_FONTS_DIR)
    message(FATAL_ERROR "xiaozhi-fonts component was not resolved")
endif()

set(FONT_20 "${XIAOZHI_FONTS_DIR}/cbin/font_puhui_common_20_4.bin")
set(FONT_30 "${XIAOZHI_FONTS_DIR}/cbin/font_puhui_common_30_4.bin")
set(PROMPT_SOURCE "${REPO_ROOT}/examples/factory/spiffs/xiaozhi")
set(PROMPT_FILES
    "${PROMPT_SOURCE}/0.ogg"
    "${PROMPT_SOURCE}/1.ogg"
    "${PROMPT_SOURCE}/2.ogg"
    "${PROMPT_SOURCE}/3.ogg"
    "${PROMPT_SOURCE}/4.ogg"
    "${PROMPT_SOURCE}/5.ogg"
    "${PROMPT_SOURCE}/6.ogg"
    "${PROMPT_SOURCE}/7.ogg"
    "${PROMPT_SOURCE}/8.ogg"
    "${PROMPT_SOURCE}/9.ogg"
    "${PROMPT_SOURCE}/activation.ogg"
    "${PROMPT_SOURCE}/success.ogg"
)
add_custom_command(
    OUTPUT "${STORAGE_STAMP}"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${STORAGE_STAGING_DIR}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${STORAGE_STAGING_DIR}/fonts"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${STORAGE_STAGING_DIR}/xiaozhi"
    COMMAND "${CMAKE_COMMAND}" -E copy "${FONT_20}" "${STORAGE_STAGING_DIR}/fonts/font20.bin"
    COMMAND "${CMAKE_COMMAND}" -E copy "${FONT_30}" "${STORAGE_STAGING_DIR}/xiaozhi/font.bin"
    COMMAND "${CMAKE_COMMAND}" -E copy ${PROMPT_FILES} "${STORAGE_STAGING_DIR}/xiaozhi/"
    COMMAND "${CMAKE_COMMAND}" -E touch "${STORAGE_STAMP}"
    DEPENDS "${FONT_20}" "${FONT_30}" ${PROMPT_FILES}
    COMMENT "Staging product SPIFFS resources"
    VERBATIM
)
add_custom_target(product_storage_stage DEPENDS "${STORAGE_STAMP}")
spiffs_create_partition_image(storage "${STORAGE_STAGING_DIR}"
    FLASH_IN_PROJECT
    DEPENDS product_storage_stage
)
