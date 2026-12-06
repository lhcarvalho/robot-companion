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
    uint8_t mac[6];
    printf("PATO WIFI RADIO STATUS %s\n", esp_err_to_name(esp_wifi_get_mac(WIFI_IF_STA, mac)));
    for (int attempt = 1; attempt <= 2; ++attempt) {
        wifi_scan_config_t scan = {
            .scan_type = attempt == 1 ? WIFI_SCAN_TYPE_PASSIVE : WIFI_SCAN_TYPE_ACTIVE,
            .scan_time = { .passive = 350, .active = { .min = 100, .max = 160 } },
        };
        printf("PATO WIFI SCAN START %s\n", attempt == 1 ? "PASSIVE" : "ACTIVE");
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
