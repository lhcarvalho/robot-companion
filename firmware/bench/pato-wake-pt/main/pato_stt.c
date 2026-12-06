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
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "nvs_flash.h"
#include "cJSON.h"
#include "mbedtls/base64.h"
#include "pato_record.h"
#include "pato_text.h"

#define GOT_IP BIT0
#define LOST_LINK BIT1
static EventGroupHandle_t events;
static char api_key[160];

static void scrub(void *data,size_t n) {
    volatile uint8_t *p=data;
    while(n--)*p++=0;
}
static bool line(char *out,size_t max,int64_t until) {
    size_t n=0;
    bool overflow=false;
    while(esp_timer_get_time()<until){
        uint8_t c;
        if(uart_read_bytes(UART_NUM_0,&c,1,pdMS_TO_TICKS(125))!=1)continue;
        if(c=='\r')continue;
        if(c=='\n'){out[n]=0;return n>0&&!overflow;}
        if(c<32||c==127||n+1>=max){overflow=true;continue;}
        out[n++]=(char)c;
    }
    out[n]=0;return false;
}
static void event(void *arg,esp_event_base_t base,int32_t id,void *data) {
    if(base==IP_EVENT && id==IP_EVENT_STA_GOT_IP){xEventGroupClearBits(events,LOST_LINK);xEventGroupSetBits(events,GOT_IP);}
    if(base==WIFI_EVENT && id==WIFI_EVENT_STA_DISCONNECTED){xEventGroupClearBits(events,GOT_IP);xEventGroupSetBits(events,LOST_LINK);}
}

bool pato_stt_connect(void) {
    char ssid[33]={0},pass[65]={0},ts[24]={0},magic[24]={0};
    wifi_config_t conf={0};
    if(uart_driver_install(UART_NUM_0,1024,0,0,NULL,0)!=ESP_OK)return false;
    uart_flush_input(UART_NUM_0);
    puts("PATO STT INPUT");fflush(stdout);
    int64_t until=esp_timer_get_time()+300000000;
    bool sync=false;
    while(esp_timer_get_time()<until){
        if(line(magic,sizeof magic,until)&&!strcmp(magic,"PATO STT")){sync=true;break;}
    }
    bool ok=sync&&line(ssid,sizeof ssid,until)&&line(pass,sizeof pass,until)&&
        line(api_key,sizeof api_key,until)&&line(ts,sizeof ts,until);
    uart_driver_delete(UART_NUM_0);
    const uint64_t epoch=strtoull(ts,NULL,10);
    if(!ok||strlen(pass)<8||strlen(pass)>63||strncmp(api_key,"sk-or-",6)||
       epoch<1767225600||epoch>1924992000){ok=false;goto done;}
    const struct timeval tv={.tv_sec=(time_t)epoch};
    if(settimeofday(&tv,NULL)!=0){ok=false;goto done;}
    memcpy(conf.sta.ssid,ssid,strlen(ssid));
    memcpy(conf.sta.password,pass,strlen(pass));
    conf.sta.threshold.authmode=WIFI_AUTH_WPA2_PSK;
    conf.sta.scan_method=WIFI_ALL_CHANNEL_SCAN;
    events=xEventGroupCreate();
    wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();
    init.nvs_enable=0;
    ok=events && nvs_flash_init()==ESP_OK && esp_netif_init()==ESP_OK &&
       esp_event_loop_create_default()==ESP_OK && esp_netif_create_default_wifi_sta() &&
       esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,event,NULL)==ESP_OK &&
       esp_event_handler_register(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,event,NULL)==ESP_OK &&
       esp_wifi_init(&init)==ESP_OK && esp_wifi_set_storage(WIFI_STORAGE_RAM)==ESP_OK &&
       esp_wifi_set_mode(WIFI_MODE_STA)==ESP_OK && esp_wifi_start()==ESP_OK &&
       esp_wifi_set_config(WIFI_IF_STA,&conf)==ESP_OK && esp_wifi_connect()==ESP_OK;
    scrub(&conf,sizeof conf);
    if(ok)ok=(xEventGroupWaitBits(events,GOT_IP|LOST_LINK,pdFALSE,pdFALSE,pdMS_TO_TICKS(25000))&GOT_IP)!=0;
done:
    scrub(&conf,sizeof conf);scrub(ssid,sizeof ssid);scrub(pass,sizeof pass);
    if(!ok)scrub(api_key,sizeof api_key);
    puts(ok?"PATO STT WIFI OK":"PATO STT WIFI ERROR");fflush(stdout);
    return ok;
}
struct response {char body[4096];size_t n;bool overflow;};
static esp_err_t recv_http(esp_http_client_event_t *e) {
    struct response *r=e->user_data;
    if(e->event_id==HTTP_EVENT_ON_DATA && e->data_len>0){
        size_t n=(size_t)e->data_len;
        if(n>sizeof r->body-1-r->n){r->overflow=true;return ESP_OK;}
        memcpy(r->body+r->n,e->data,n);r->n+=n;r->body[r->n]=0;
    }
    return ESP_OK;
}
int pato_stt_transcribe(const int16_t *pcm,size_t samples,char *out,size_t cap) {
    out[0]=0;
    if(!events||!(xEventGroupGetBits(events)&GOT_IP))return -3;
    if(!samples||samples>PATO_STT_MAX)return -4;
    static const char pre[]="{\"model\":\"openai/whisper-large-v3-turbo\",\"language\":\"pt\",\"provider\":{\"data_collection\":\"deny\",\"zdr\":true},\"input_audio\":{\"format\":\"wav\",\"data\":\"";
    static const char post[]="\"}}";
    const size_t wav_n=PATO_WAV_HEADER+sizeof(*pcm)*samples;
    const size_t body_cap=sizeof pre-1+4*((wav_n+2)/3)+sizeof post;
    uint8_t *wav=heap_caps_malloc(wav_n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    char *body=heap_caps_malloc(body_cap,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    struct response *r=calloc(1,sizeof(*r));
    int status=-4;
    if(!wav||!body||!r)goto done;
    pato_wav_header(wav,samples);
    memcpy(wav+PATO_WAV_HEADER,pcm,sizeof(*pcm)*samples);
    memcpy(body,pre,sizeof pre-1);
    size_t enc=0;
    if(mbedtls_base64_encode((uint8_t*)body+sizeof pre-1,body_cap-(sizeof pre-1),&enc,wav,wav_n)!=0)goto done;
    memcpy(body+sizeof pre-1+enc,post,sizeof post);
    esp_http_client_config_t cfg={
        .url="https://openrouter.ai/api/v1/audio/transcriptions",.method=HTTP_METHOD_POST,
        .crt_bundle_attach=esp_crt_bundle_attach,.disable_auto_redirect=true,
        .timeout_ms=30000,.event_handler=recv_http,.user_data=r,
    };
    esp_http_client_handle_t h=esp_http_client_init(&cfg);
    if(h){
        char bearer[sizeof api_key+8];
        snprintf(bearer,sizeof bearer,"Bearer %s",api_key);
        if(esp_http_client_set_header(h,"Authorization",bearer)==ESP_OK &&
           esp_http_client_set_header(h,"Content-Type","application/json")==ESP_OK &&
           esp_http_client_set_post_field(h,body,(int)(sizeof pre-1+enc+sizeof post-1))==ESP_OK &&
           esp_http_client_perform(h)==ESP_OK){
            status=esp_http_client_get_status_code(h);
            if(status==200){
                cJSON *root=r->overflow?NULL:cJSON_Parse(r->body);
                const char *text=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(root,"text"));
                size_t n=text?strlen(text):0;
                if(n && n<cap)memcpy(out,text,n+1);
                else status=-5;
                if(text)scrub((void*)text,n);
                cJSON_Delete(root);
            }
        }
        esp_http_client_cleanup(h);scrub(bearer,sizeof bearer);
    }
done:
    if(wav){scrub(wav,wav_n);free(wav);}
    if(body){scrub(body,body_cap);free(body);}
    if(r){scrub(r,sizeof *r);free(r);}
    printf("PATO STT HTTP %d\n",status);return status;
}

/* One stateless turn, no tools, no audio, no transcript logging. */
int pato_chat_reply(const char *question,char *out,size_t cap) {
    out[0]=0;
    if(!events||!(xEventGroupGetBits(events)&GOT_IP))return -3;
    if(!question||!*question)return -5;
    int status=-4;
    struct response *r=calloc(1,sizeof(*r));
    cJSON *root=cJSON_CreateObject();
    char *body=NULL;
    if(!r||!root)goto done;
    cJSON *provider=cJSON_AddObjectToObject(root,"provider");
    cJSON *reasoning=cJSON_AddObjectToObject(root,"reasoning");
    cJSON *messages=cJSON_AddArrayToObject(root,"messages");
    if(!provider||!reasoning||!messages ||
       !cJSON_AddStringToObject(root,"model","~deepseek/deepseek-flash-latest")||
       !cJSON_AddStringToObject(provider,"data_collection","deny")||
       !cJSON_AddBoolToObject(provider,"zdr",true)||
       !cJSON_AddBoolToObject(reasoning,"enabled",false)||
       !cJSON_AddNumberToObject(root,"max_tokens",128)||
       !cJSON_AddBoolToObject(root,"stream",false))goto done;
    const char *roles[]={"system","user"};
    const char *contents[]={
        "Você é o Pato, um robô de mesa. Responda em português do Brasil, em até duas frases curtas, sem Markdown. Se não souber, diga isso. Não finja ter ferramentas, internet ao vivo ou acesso físico.",
        question
    };
    for(unsigned i=0;i<2;i++){
        cJSON *m=cJSON_CreateObject();
        if(!m)goto done;
        if(!cJSON_AddItemToArray(messages,m)){cJSON_Delete(m);goto done;}
        if(!cJSON_AddStringToObject(m,"role",roles[i])||!cJSON_AddStringToObject(m,"content",contents[i]))goto done;
    }
    body=cJSON_PrintUnformatted(root);
    if(!body)goto done;
    esp_http_client_config_t cfg={
        .url="https://openrouter.ai/api/v1/chat/completions",.method=HTTP_METHOD_POST,
        .crt_bundle_attach=esp_crt_bundle_attach,.disable_auto_redirect=true,
        .timeout_ms=24000,.event_handler=recv_http,.user_data=r,
    };
    esp_http_client_handle_t h=esp_http_client_init(&cfg);
    if(h){
        char bearer[sizeof api_key+8];
        snprintf(bearer,sizeof bearer,"Bearer %s",api_key);
        if(esp_http_client_set_header(h,"Authorization",bearer)==ESP_OK &&
           esp_http_client_set_header(h,"Content-Type","application/json")==ESP_OK &&
           esp_http_client_set_post_field(h,body,(int)strlen(body))==ESP_OK &&
           esp_http_client_perform(h)==ESP_OK){
            status=esp_http_client_get_status_code(h);
            if(status==200){
                cJSON *result=r->overflow?NULL:cJSON_Parse(r->body);
                const cJSON *first=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(result,"choices"),0);
                cJSON *item=cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(first,"message"),"content");
                const char *text=cJSON_GetStringValue(item);
                size_t n=text?strlen(text):0;
                if(n&&n<cap)memcpy(out,text,n+1);
                else status=-5;
                if(text)scrub((void*)text,n);
                cJSON_Delete(result);
            }
        }
        esp_http_client_cleanup(h);scrub(bearer,sizeof bearer);
    }
done:
    const cJSON *arr=cJSON_GetObjectItemCaseSensitive(root,"messages");
    const char *q=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(arr,1),"content"));
    if(q)scrub((void*)q,strlen(q));
    cJSON_Delete(root);
    if(body){scrub(body,strlen(body));cJSON_free(body);}
    if(r){scrub(r,sizeof(*r));free(r);}
    printf("PATO CHAT HTTP %d\n",status);return status;
}
