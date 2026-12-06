if(PATO_JOIN)
  set(test_source "wifi_join.c")
else()
  set(test_source "wifi_scan.c")
endif()
idf_component_register(SRCS "${test_source}" INCLUDE_DIRS "."
    REQUIRES esp_event esp_netif esp_wifi nvs_flash esp_driver_uart esp_timer lwip)
