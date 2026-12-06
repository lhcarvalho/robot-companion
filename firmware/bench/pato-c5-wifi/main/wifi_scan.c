#include <stdio.h>
#include "esp_err.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#define CHECK(call) do { \
    esp_err_t e = (call); \
    if (e != ESP_OK) { printf("PATO WIFI ERROR %s %s\n", #call, esp_err_to_name(e)); return; } \
} while (0)

void app_main(void)
{
    puts("PATO WIFI START");
    CHECK(nvs_flash_init());  // Read only; never erase to recover.
    CHECK(esp_netif_init());
    CHECK(esp_event_loop_create_default());
    if (esp_netif_create_default_wifi_sta() == NULL) {
        puts("PATO WIFI ERROR netif");
        return;
    }
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = 0;
    CHECK(esp_wifi_init(&cfg));
    CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    CHECK(esp_wifi_start());
    puts("PATO WIFI READY");
    for (int attempt = 1; attempt <= 3; ++attempt) {
        wifi_scan_config_t scan = {.scan_type = WIFI_SCAN_TYPE_PASSIVE};
        CHECK(esp_wifi_scan_start(&scan, true));
        uint16_t count = 0;
        CHECK(esp_wifi_scan_get_ap_num(&count));
        CHECK(esp_wifi_clear_ap_list());
        printf("PATO WIFI SCAN %d NETWORKS %u\n", attempt, (unsigned)count);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    CHECK(esp_wifi_stop());
    puts("PATO WIFI DONE");
}
