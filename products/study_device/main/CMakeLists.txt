idf_component_register(
    SRCS
        "main.cpp"
        "product_display.cpp"
    INCLUDE_DIRS
        "."
    REQUIRES
        Pomodoro
        Settings
        XiaozhiApp
        audio_session
        brookesia_core
        chat_history
        espressif__esp_lvgl_adapter
        factory_io
        nvs_flash
        rtc_service
        storage_service
        system_status
        usb_storage
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers)
