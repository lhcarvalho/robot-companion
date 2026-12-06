#include <stdio.h>
#include <string.h>
#include "driver/uart.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "lwip/netdb.h"
#include "nvs_flash.h"

#define GOT_IP BIT0
#define DISCONNECTED BIT1
#define METADATA_TIMEOUT_S 90
#define CHECK(call) do { err = (call); if (err != ESP_OK) { \
    printf("PATO WIFI ERROR %s %s\n", #call, esp_err_to_name(err)); goto done; \
} } while (0)

static EventGroupHandle_t events;
static void clear_secret(void *data, size_t size) {
    volatile unsigned char *p = data;
    while (size--) *p++ = 0;
}

static void event(void *arg, esp_event_base_t base, int32_t id, void *data) {
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP)
        xEventGroupSetBits(events, GOT_IP);
    else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *d = data;
        printf("PATO WIFI DISCONNECT REASON %u\n", (unsigned)d->reason);
        xEventGroupSetBits(events, DISCONNECTED);
    }
}

static bool read_line(char *out, size_t capacity, int64_t deadline) {
    size_t n = 0;
    while (esp_timer_get_time() < deadline) {
        unsigned char b;
        if (uart_read_bytes(UART_NUM_0, &b, 1, pdMS_TO_TICKS(150)) != 1)
            continue;
        if (b == '\n') { out[n] = 0; return n != 0; }
        if (b == '\r') continue;
        if (b < 32 || b == 127 || n + 1 >= capacity) return false;
        out[n++] = (char)b;
    }
    return false;
}

void app_main(void) {
    wifi_config_t target = {0};
    char ssid[33] = {0}, pass[65] = {0}, magic[12] = {0};
    esp_err_t err;
    bool uart_started = false, wifi_started = false;
    struct addrinfo *dns = NULL;
    puts("PATO WIFI JOIN START");
    events = xEventGroupCreate();
    if (!events) { puts("PATO WIFI ERROR event group"); goto done; }
    CHECK(nvs_flash_init());
    CHECK(esp_netif_init());
    CHECK(esp_event_loop_create_default());
    if (!esp_netif_create_default_wifi_sta()) {
        puts("PATO WIFI ERROR netif"); goto done;
    }
    CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, event, NULL));
    CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, event, NULL));
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = 0;
    CHECK(esp_wifi_init(&cfg));
    CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    CHECK(esp_wifi_start());
    wifi_started = true;
    CHECK(uart_driver_install(UART_NUM_0, 1024, 0, 0, NULL, 0));
    uart_started = true;
    CHECK(uart_flush_input(UART_NUM_0));
    const int64_t deadline = esp_timer_get_time() + METADATA_TIMEOUT_S * 1000000LL;
    puts("PATO WIFI JOIN INPUT");
    fflush(stdout);
    bool found = false;
    while (esp_timer_get_time() < deadline) {
        if (read_line(magic, sizeof magic, deadline) && strcmp(magic, "PATO JOIN") == 0) {
            found = true; break;
        }
    }
    if (!found) { puts("PATO WIFI ERROR SERIAL_HANDSHAKE"); goto done; }
    puts("PATO WIFI JOIN HANDSHAKE");
    if (!read_line(ssid, sizeof ssid, deadline)) {
        puts("PATO WIFI ERROR SERIAL_SSID"); goto done;
    }
    if (!read_line(pass, sizeof pass, deadline) || strlen(pass) < 8 || strlen(pass) > 63) {
        puts("PATO WIFI ERROR SERIAL_PASSWORD"); goto done;
    }
    memcpy(target.sta.ssid, ssid, strlen(ssid));
    memcpy(target.sta.password, pass, strlen(pass));
    clear_secret(pass, sizeof pass);
    clear_secret(ssid, sizeof ssid);
    target.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    target.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    CHECK(esp_wifi_set_config(WIFI_IF_STA, &target));
    clear_secret(&target, sizeof target);
    xEventGroupClearBits(events, GOT_IP | DISCONNECTED);
    CHECK(esp_wifi_connect());
    EventBits_t got = xEventGroupWaitBits(events, GOT_IP | DISCONNECTED, pdFALSE, pdFALSE, pdMS_TO_TICKS(25000));
    if (!(got & GOT_IP)) { puts("PATO WIFI ERROR NO_IP"); goto done; }
    puts("PATO WIFI JOIN GOT_IP");
    struct addrinfo hints = { .ai_family = AF_INET, .ai_socktype = SOCK_STREAM };
    if (getaddrinfo("openrouter.ai", "443", &hints, &dns) == 0 && dns) {
        puts("PATO WIFI OPENROUTER DNS_OK");
        freeaddrinfo(dns);
    } else {
        puts("PATO WIFI OPENROUTER DNS_FAIL");
    }
done:
    clear_secret(pass, sizeof pass);
    clear_secret(ssid, sizeof ssid);
    clear_secret(&target, sizeof target);
    if (wifi_started) {
        esp_wifi_disconnect();
        esp_wifi_stop();
    }
    if (uart_started) uart_driver_delete(UART_NUM_0);
    puts("PATO WIFI JOIN DONE");
    fflush(stdout);
}
