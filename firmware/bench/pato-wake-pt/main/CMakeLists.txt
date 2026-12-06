idf_component_register(SRCS "pato_wake.c" "pato_stt.c" INCLUDE_DIRS "." REQUIRES esp_driver_i2s esp_driver_i2c esp_driver_gpio esp_driver_spi esp_driver_touch_sens esp_timer esp-sr esp_event esp_netif esp_wifi nvs_flash esp_driver_uart lwip esp_http_client mbedtls json)
idf_component_get_property(SR_DIR espressif__esp-sr COMPONENT_DIR)
idf_build_get_property(BUILD_PATH BUILD_DIR)
idf_build_get_property(SDKCONF SDKCONFIG)
idf_build_get_property(PYTHON_BIN PYTHON)
set(MODEL_IMAGE "${BUILD_PATH}/srmodels/srmodels.bin")
add_custom_command(OUTPUT "${MODEL_IMAGE}"
    COMMAND "${PYTHON_BIN}" "${SR_DIR}/model/movemodel.py" -d1 "${SDKCONF}" -d2 "${SR_DIR}" -d3 "${BUILD_PATH}"
    DEPENDS "${SDKCONF}" VERBATIM)
add_custom_target(pato_wake_pack DEPENDS "${MODEL_IMAGE}")
target_add_binary_data(${COMPONENT_LIB} "${MODEL_IMAGE}" BINARY DEPENDS pato_wake_pack)
