#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/time.h>
#include "driver/uart.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "cJSON.h"

#define GOT_IP BIT0
#define LOST_LINK BIT1
#define NS "pato_or_test"
#define PENDING (-1)
#define CONSUMED (-2)
#define NO_IP (-3)
#define TLS_FAIL (-4)
#define BAD_CLOCK (-5)

static EventGroupHandle_t events;
static void scrub(void *data, size_t len) {
    volatile unsigned char *p=data;
    while (len--) *p++=0;
}
static void event(void *arg, esp_event_base_t base, int32_t id, void *data) {
    if (base==IP_EVENT && id==IP_EVENT_STA_GOT_IP) xEventGroupSetBits(events,GOT_IP);
    if (base==WIFI_EVENT && id==WIFI_EVENT_STA_DISCONNECTED) xEventGroupSetBits(events,LOST_LINK);
}
static bool line(char *out, size_t max, int64_t until) {
    size_t n=0;
    while (esp_timer_get_time()<until) {
        unsigned char c;
        if (uart_read_bytes(UART_NUM_0,&c,1,pdMS_TO_TICKS(125))!=1) continue;
        if (c=='\r') continue;
        if (c=='\n') { out[n]=0; return n>0; }
        if (c<32 || c==127 || n+1>=max) return false;
        out[n++]=(char)c;
    }
    return false;
}
struct input { char ssid[33], pass[65], key[160]; uint64_t epoch; };
struct response { char body[4096]; size_t len; bool overflow; };
static esp_err_t recv_http(esp_http_client_event_t *e) {
    struct response *r=e->user_data;
    if (e->event_id==HTTP_EVENT_ON_DATA && e->data_len>0) {
        size_t n=(size_t)e->data_len;
        if (n>sizeof r->body-1-r->len) { r->overflow=true; return ESP_OK; }
        memcpy(r->body+r->len,e->data,n);
        r->len+=n; r->body[r->len]=0;
    }
    return ESP_OK;
}
static int request_llm(const char *key, bool *match) {
    static const char payload[] =
        "{\"model\":\"deepseek/deepseek-v4-flash\",\"messages\":["
        "{\"role\":\"user\",\"content\":\"Responda apenas: PATO OK\"}],"
        "\"max_tokens\":64,\"stream\":false,\"reasoning\":{\"enabled\":false}}";
    struct response *r=calloc(1,sizeof *r);
    if (!r) return TLS_FAIL;
    esp_http_client_config_t cfg={
        .url="https://openrouter.ai/api/v1/chat/completions",
        .method=HTTP_METHOD_POST,
        .crt_bundle_attach=esp_crt_bundle_attach,
        .disable_auto_redirect=true,
        .timeout_ms=18000,
        .event_handler=recv_http,
        .user_data=r,
    };
    esp_http_client_handle_t h=esp_http_client_init(&cfg);
    int code=TLS_FAIL;
    char bearer[170]={0};
    if (h) {
        snprintf(bearer,sizeof bearer,"Bearer %s",key);
        if (esp_http_client_set_header(h,"Authorization",bearer)==ESP_OK &&
            esp_http_client_set_header(h,"Content-Type","application/json")==ESP_OK &&
            esp_http_client_set_post_field(h,payload,sizeof payload-1)==ESP_OK &&
            esp_http_client_perform(h)==ESP_OK) {
            code=esp_http_client_get_status_code(h);
            if (code==200 && !r->overflow) {
                cJSON *root=cJSON_Parse(r->body);
                const cJSON *choice=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(root,"choices"),0);
                const cJSON *msg=cJSON_GetObjectItemCaseSensitive(choice,"message");
                const char *answer=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(msg,"content"));
                *match=answer && (!strcmp(answer,"PATO OK") || !strcmp(answer,"PATO OK."));
                cJSON_Delete(root);
            }
        }
        esp_http_client_cleanup(h);
    }
    scrub(bearer,sizeof bearer);
    scrub(r,sizeof *r);
    free(r);
    return code;
}
static int try_wifi(struct input *in, bool *match) {
    static const uint64_t MIN_EPOCH=1767225600, MAX_EPOCH=1924992000;
    if (in->epoch<MIN_EPOCH || in->epoch>MAX_EPOCH) return BAD_CLOCK;
    struct timeval t={.tv_sec=(time_t)in->epoch};
    if (settimeofday(&t,NULL)!=0) return BAD_CLOCK;
    wifi_config_t conf={0};
    memcpy(conf.sta.ssid,in->ssid,strlen(in->ssid));
    memcpy(conf.sta.password,in->pass,strlen(in->pass));
    conf.sta.threshold.authmode=WIFI_AUTH_WPA2_PSK;
    conf.sta.scan_method=WIFI_ALL_CHANNEL_SCAN;
    int code=NO_IP;
    bool started=false;
    events=xEventGroupCreate();
    wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();
    init.nvs_enable=0;
    if (!events || esp_netif_init()!=ESP_OK || esp_event_loop_create_default()!=ESP_OK ||
        !esp_netif_create_default_wifi_sta() ||
        esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,event,NULL)!=ESP_OK ||
        esp_event_handler_register(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,event,NULL)!=ESP_OK ||
        esp_wifi_init(&init)!=ESP_OK || esp_wifi_set_storage(WIFI_STORAGE_RAM)!=ESP_OK ||
        esp_wifi_set_mode(WIFI_MODE_STA)!=ESP_OK || esp_wifi_start()!=ESP_OK) goto done;
    started=true;
    if (esp_wifi_set_config(WIFI_IF_STA,&conf)!=ESP_OK || esp_wifi_connect()!=ESP_OK) goto done;
    scrub(&conf,sizeof conf);
    if (!(xEventGroupWaitBits(events,GOT_IP|LOST_LINK,pdFALSE,pdFALSE,pdMS_TO_TICKS(25000))&GOT_IP))
        goto done;
    puts("PATO LLM WIFI OK");
    code=request_llm(in->key,match);
done:
    scrub(&conf,sizeof conf);
    if (started) esp_wifi_stop();
    return code;
}
static bool get_in(nvs_handle_t h, struct input *in) {
    size_t s=sizeof in->ssid,p=sizeof in->pass,k=sizeof in->key;
    return nvs_get_str(h,"ssid",in->ssid,&s)==ESP_OK &&
           nvs_get_str(h,"pass",in->pass,&p)==ESP_OK &&
           nvs_get_str(h,"key",in->key,&k)==ESP_OK &&
           nvs_get_u64(h,"epoch",&in->epoch)==ESP_OK;
}
static void provision(nvs_handle_t h, struct input *in) {
    if (uart_driver_install(UART_NUM_0,1024,0,0,NULL,0)!=ESP_OK) return;
    uart_flush_input(UART_NUM_0);
    char magic[16], epoch[20];
    int64_t until=esp_timer_get_time()+90000000;
    puts("PATO LLM INPUT"); fflush(stdout);
    bool sync=false;
    while (esp_timer_get_time()<until) {
        if (line(magic,sizeof magic,until) && !strcmp(magic,"PATO LLM")) { sync=true; break; }
    }
    if (sync && line(in->ssid,sizeof in->ssid,until) && line(in->pass,sizeof in->pass,until) &&
        line(in->key,sizeof in->key,until) && line(epoch,sizeof epoch,until) &&
        strlen(in->pass)>=8 && strlen(in->pass)<=63 && !strncmp(in->key,"sk-or-",6)) {
        char *end=NULL;
        in->epoch=strtoull(epoch,&end,10);
        if (end && !*end && in->epoch>=1767225600 && in->epoch<=1924992000 &&
            nvs_set_str(h,"ssid",in->ssid)==ESP_OK &&
            nvs_set_str(h,"pass",in->pass)==ESP_OK &&
            nvs_set_str(h,"key",in->key)==ESP_OK &&
            nvs_set_u64(h,"epoch",in->epoch)==ESP_OK &&
            nvs_set_i32(h,"result",PENDING)==ESP_OK && nvs_commit(h)==ESP_OK) {
            puts("PATO LLM PROVISIONED"); goto finish;
        }
    }
    nvs_erase_all(h);
    nvs_commit(h);
    puts("PATO LLM PROVISION ERROR");
finish:
    scrub(in,sizeof *in);
    uart_driver_delete(UART_NUM_0);
    fflush(stdout);
}

void app_main(void) {
    nvs_handle_t h;
    if (nvs_flash_init()!=ESP_OK || nvs_open(NS,NVS_READWRITE,&h)!=ESP_OK) {
        puts("PATO LLM NVS ERROR"); return;
    }
    struct input in={0};
    int32_t status=0;
    if (nvs_get_i32(h,"result",&status)!=ESP_OK) {
        provision(h,&in);
    } else if (status==PENDING) {
        bool valid=get_in(h,&in), match=false;
        // Remove persistent entries before attempting any internet request.
        if (nvs_erase_all(h)==ESP_OK && nvs_set_i32(h,"result",CONSUMED)==ESP_OK &&
            nvs_commit(h)==ESP_OK) {
            int code=valid?try_wifi(&in,&match):NO_IP;
            nvs_set_u8(h,"match",match);
            nvs_set_i32(h,"result",(int32_t)code);
            nvs_commit(h);
            printf("PATO LLM RESULT %d %u\n",code,(unsigned)match);
        } else puts("PATO LLM NVS CLEANUP ERROR");
    } else {
        uint8_t match=0;
        nvs_get_u8(h,"match",&match);
        printf("PATO LLM RESULT %ld %u\n",(long)status,(unsigned)match);
        // Give the serial monitor time to open following a USB reboot.
        for (int i=0;i<15;i++) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            printf("PATO LLM RESULT %ld %u\n",(long)status,(unsigned)match);
        }
    }
    scrub(&in,sizeof in);
    nvs_close(h);
}
