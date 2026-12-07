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
#include "freertos/task.h"
#include "nvs_flash.h"
#include "cJSON.h"
#include "mbedtls/base64.h"
#include "pato_record.h"
#include "pato_text.h"

#define GOT_IP BIT0
#define LOST_LINK BIT1
static EventGroupHandle_t events;
static char api_key[160];
static char claude_key[256];
static char gemini_key[256];
const char *pato_gemini_live_key(void){
    return gemini_key[0]&&events&&(xEventGroupGetBits(events)&GOT_IP)?gemini_key:NULL;
}
static bool gemini_key_valid(const char *s){
    const size_t n=strlen(s);
    if(n<24||n>=sizeof gemini_key)return false;
    for(;*s;++s){
        const unsigned char c=(unsigned char)*s;
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='_'||c=='-'))return false;
    }
    return true;
}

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
    bool sync=false, want_claude=false,want_gemini=false;
    while(esp_timer_get_time()<until){
        if(!line(magic,sizeof magic,until))continue;
        if(!strcmp(magic,"PATO GEMINI")){sync=true;want_claude=true;want_gemini=true;break;}
        if(!strcmp(magic,"PATO CLAUDE")){sync=true;want_claude=true;break;}
        if(!strcmp(magic,"PATO STT")){sync=true;break;}
    }
    bool ok=sync&&line(ssid,sizeof ssid,until)&&line(pass,sizeof pass,until)&&
        line(api_key,sizeof api_key,until)&&
        (!want_claude||line(claude_key,sizeof claude_key,until))&&
        (!want_gemini||line(gemini_key,sizeof gemini_key,until))&&line(ts,sizeof ts,until);
    uart_driver_delete(UART_NUM_0);
    const uint64_t epoch=strtoull(ts,NULL,10);
    if(!ok||strlen(pass)<8||strlen(pass)>63||strncmp(api_key,"sk-or-",6)||
       (want_claude&&strncmp(claude_key,"sk-ant-",7))||
       (want_gemini&&!gemini_key_valid(gemini_key))||epoch<1767225600||epoch>1924992000){ok=false;goto done;}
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
    if(!ok){scrub(api_key,sizeof api_key);scrub(claude_key,sizeof claude_key);scrub(gemini_key,sizeof gemini_key);}
    else{if(want_claude)puts("PATO CLAUDE READY");if(want_gemini)puts("PATO GEMINI LIVE READY");}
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
    cJSON *messages=cJSON_AddArrayToObject(root,"messages");
    if(!provider||!messages ||
       !cJSON_AddStringToObject(root,"model","mistralai/mistral-small-24b-instruct-2501")||
       !cJSON_AddStringToObject(provider,"data_collection","deny")||
       !cJSON_AddBoolToObject(provider,"zdr",true)||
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


#define PATO_SSE_LINE_CAP 16384
#include "pato_sse.h"
#include "pato_drawing.h"
#include "pato_drawing_tool.h"
#include "pato_actions.h"
#define PATO_GEMMA "google/gemma-4-26b-a4b-it"
#define PATO_LUNA "openai/gpt-6-luna"
typedef bool (*pato_sentence_fn)(void *,const char *,size_t);
typedef struct {
    pato_sse framing;
    char *out;
    size_t cap,n,sent;
    int64_t start,ttft,first;
    double cost;
    const char *resolved;
    bool drawing,display_allowed,tool_seen,tool_finish,tool_invalid;
    char tool_name[32],tool_arguments[8192];
    bool done,upstream_error,have_cost,have_finish,truncated;
    pato_sentence_fn emit;
    void *ctx;
} pato_llm_stream;
typedef struct { char user[384],answer[384]; } pato_history_pair;
static pato_history_pair history[4];
static unsigned history_count;
static esp_http_client_handle_t llm_conn;
static bool llm_emit(pato_llm_stream *s,size_t upto) {
    const char *p=s->out+s->sent;
    size_t n=upto-s->sent;
    while(n&&(*p==' '||*p=='\n'||*p=='\t'||*p=='\r')){++p;--n;}
    if(n&&!s->emit(s->ctx,p,n))return false;
    s->sent=upto;
    if(n&&!s->first)s->first=esp_timer_get_time();
    return true;
}
static bool llm_event(void *opaque,const char *data) {
    pato_llm_stream *s=opaque;
    if(!strcmp(data,"[DONE]")){s->done=true;return true;}
    if(s->done)return true;
    cJSON *j=cJSON_Parse(data);
    if(!j)return false;
    if(cJSON_GetObjectItemCaseSensitive(j,"error")){
        s->upstream_error=true;cJSON_Delete(j);return false;
    }
    const char *model=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(j,"model"));
    if(model){
        if(!strcmp(model,PATO_LUNA))s->resolved="luna";
        else if(!strcmp(model,PATO_GEMMA))s->resolved="gemma";
    }
    const cJSON *usage=cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(j,"usage"),"cost");
    if(cJSON_IsNumber(usage)){s->cost=usage->valuedouble;s->have_cost=true;}
    const cJSON *choice=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(j,"choices"),0);
    const char *finish=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(choice,"finish_reason"));
    if(finish){s->have_finish=true;s->tool_finish=!strcmp(finish,"tool_calls");}
    const cJSON *delta=cJSON_GetObjectItemCaseSensitive(choice,"delta");
    const cJSON *calls=cJSON_GetObjectItemCaseSensitive(delta,"tool_calls");
    if(calls&&(!cJSON_IsArray(calls)||cJSON_GetArraySize(calls)>0)){
        s->tool_seen=true;
        if(!s->ttft)s->ttft=esp_timer_get_time();
        const cJSON *entry=cJSON_GetArrayItem(calls,0);
        const cJSON *index=cJSON_GetObjectItemCaseSensitive(entry,"index");
        const cJSON *fn=cJSON_GetObjectItemCaseSensitive(entry,"function");
        const char *type=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(entry,"type"));
        if(!s->display_allowed||cJSON_GetArraySize(calls)!=1||!cJSON_IsNumber(index)||index->valuedouble!=0||
           (type&&strcmp(type,"function"))||
           !pato_append_fragment(s->tool_name,sizeof s->tool_name,cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(fn,"name")))||
           !pato_append_fragment(s->tool_arguments,sizeof s->tool_arguments,cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(fn,"arguments"))))
            s->tool_invalid=true;
    }
    const char *t=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(choice,"delta"),"content"));
    if(t&&*t){
        if(!s->ttft)s->ttft=esp_timer_get_time();
        size_t n=strlen(t);
        if(n>=s->cap-s->n)s->truncated=true;
        if(!s->truncated) {memcpy(s->out+s->n,t,n+1);s->n+=n;}
        // Record the first sentence without opening a second connection.
        if(!s->first&&pato_first_boundary(s->out,s->n))s->first=esp_timer_get_time();
    }
    cJSON_Delete(j);
    return true;
}
static bool llm_msg(cJSON *messages,const char *role,const char *content) {
    cJSON *m=cJSON_CreateObject();
    if(!m)return false;
    if(!cJSON_AddItemToArray(messages,m)){cJSON_Delete(m);return false;}
    return cJSON_AddStringToObject(m,"role",role)&&cJSON_AddStringToObject(m,"content",content);
}
#include "pato_claude.inc"

static int llm_attempt(const char *question,pato_llm_stream *s,bool reasoning,bool gemma_only) {
    cJSON *root=cJSON_CreateObject();
    int http=-4; bool drained=false;
    char auth[168]={0},*body=NULL;
    if(!root)goto done;
    cJSON *p=cJSON_AddObjectToObject(root,"provider"),*messages=cJSON_AddArrayToObject(root,"messages");
    if(!p||!messages||
       !cJSON_AddStringToObject(root,"model",gemma_only?PATO_GEMMA:PATO_LUNA)||
       !cJSON_AddStringToObject(p,"data_collection","deny")||!cJSON_AddBoolToObject(p,"zdr",true)||
       !cJSON_AddBoolToObject(root,"stream",true)||!cJSON_AddNumberToObject(root,"max_tokens",s->drawing?2200:150))goto done;
    if(!gemma_only&&!s->drawing){
        cJSON *m=cJSON_AddArrayToObject(root,"models");
        cJSON *g=m?cJSON_CreateString(PATO_GEMMA):NULL,*l=m?cJSON_CreateString(PATO_LUNA):NULL;
        if(!m||!g||!l){cJSON_Delete(g);cJSON_Delete(l);goto done;}
        cJSON_AddItemToArray(m,l);cJSON_AddItemToArray(m,g);
    }
    if(!s->drawing){
        cJSON *usage=cJSON_AddObjectToObject(root,"usage");
        if(!usage||!cJSON_AddBoolToObject(usage,"include",true)||
           !cJSON_AddStringToObject(p,"sort","latency")||!cJSON_AddNumberToObject(root,"temperature",0.7))goto done;
    }
    if(s->drawing){
        if(!cJSON_AddBoolToObject(p,"require_parameters",true))goto done;
        cJSON *tools=cJSON_Parse(drawing_tool);
        if(!tools)goto done;
        if(!cJSON_AddItemToObject(root,"tools",tools)){cJSON_Delete(tools);goto done;}
        cJSON *choice=cJSON_AddObjectToObject(root,"tool_choice");
        cJSON *fn=choice?cJSON_AddObjectToObject(choice,"function"):NULL;
        if(!fn||!cJSON_AddStringToObject(choice,"type","function")||
            !cJSON_AddStringToObject(fn,"name","mostrar_desenho"))goto done;
    }
    if(reasoning){
        cJSON *r=cJSON_AddObjectToObject(root,"reasoning");
        if(!r||!cJSON_AddBoolToObject(r,"enabled",false))goto done;
    }
    if(!llm_msg(messages,"system",s->drawing?drawing_prompt:"Você é o Pato, um robô simpático. Fale em português do Brasil, em até duas frases curtas, sem Markdown ou emojis. Escreva números por extenso e admita quando não souber."))goto done;
    for(unsigned i=0;!s->display_allowed&&i<history_count;i++)if(!llm_msg(messages,"user",history[i].user)||!llm_msg(messages,"assistant",history[i].answer))goto done;
    if(!llm_msg(messages,"user",question))goto done;
    body=cJSON_PrintUnformatted(root);
    if(!body)goto done;
    if(!llm_conn){
        const esp_http_client_config_t cfg={.url="https://openrouter.ai/api/v1/chat/completions",
          .method=HTTP_METHOD_POST,.crt_bundle_attach=esp_crt_bundle_attach,.keep_alive_enable=true,
          .disable_auto_redirect=true,.timeout_ms=5000,.buffer_size=2048,.buffer_size_tx=4096};
        llm_conn=esp_http_client_init(&cfg);
    }
    if(!llm_conn)goto done;
    const int64_t attempt=esp_timer_get_time();
    snprintf(auth,sizeof auth,"Bearer %s",api_key);
    if(esp_http_client_set_header(llm_conn,"Authorization",auth)!=ESP_OK||
       esp_http_client_set_header(llm_conn,"Content-Type","application/json")!=ESP_OK||
       esp_http_client_set_header(llm_conn,"Accept","text/event-stream")!=ESP_OK||
       esp_http_client_set_timeout_ms(llm_conn,5000)!=ESP_OK||
       esp_http_client_open(llm_conn,(int)strlen(body))!=ESP_OK)goto done;
    if(esp_http_client_write(llm_conn,body,(int)strlen(body))!=(int)strlen(body))goto done;
    (void)esp_http_client_fetch_headers(llm_conn);
    http=esp_http_client_get_status_code(llm_conn);
    if(http!=200)goto done;
    while(!esp_http_client_is_complete_data_received(llm_conn)){
        char chunk[512];
        int64_t remaining=5000-(esp_timer_get_time()-attempt)/1000;
        if((!s->first&&!s->tool_seen&&remaining<=0)||esp_timer_get_time()-attempt>(s->drawing?25000000:12000000)){http=-6;goto done;}
        if(!s->first&&!s->tool_seen)esp_http_client_set_timeout_ms(llm_conn,(int)remaining);
        else esp_http_client_set_timeout_ms(llm_conn,5000);
        int n=esp_http_client_read(llm_conn,chunk,sizeof chunk);
        if(n<=0){
            if(esp_http_client_is_complete_data_received(llm_conn))break;
            if(s->done||s->have_finish){http=(s->n||s->tool_seen)?200:-5;break;}
            if(n==0||n==-ESP_ERR_HTTP_EAGAIN){vTaskDelay(pdMS_TO_TICKS(10));continue;}
            printf("PATO LLM TRANSPORT read=%d finish=%d\n",n,s->have_finish);
            http=-6;break;
        }
        if(!pato_sse_feed(&s->framing,chunk,(size_t)n,llm_event,s)){
            printf("PATO LLM FRAMING bytes=%u upstream=%d\n",(unsigned)s->framing.used,s->upstream_error);
            http=-6;goto done;
        }
    }
    drained=esp_http_client_is_complete_data_received(llm_conn);
    if(http==200&&(!s->done&&!s->have_finish))http=-6;
    if(http==200&&(!s->n&&!s->tool_seen))http=-5;
    if(http==200&&(s->upstream_error||s->truncated))http=-5;
done:
    if(llm_conn&&!drained){esp_http_client_cleanup(llm_conn);llm_conn=NULL;}
    if(llm_conn)esp_http_client_delete_header(llm_conn,"Authorization");
    scrub(auth,sizeof auth);
    if(body){scrub(body,strlen(body));cJSON_free(body);}
    if(root){
        cJSON *a=cJSON_GetObjectItemCaseSensitive(root,"messages"),*m;
        cJSON_ArrayForEach(m,a){
            char *t=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(m,"content"));
            if(t)scrub(t,strlen(t));
        }
        cJSON_Delete(root);
    }
    return http;
}
static void prepare_llm(pato_llm_stream *s,char *out,size_t cap,pato_sentence_fn emit,void *ctx,int64_t start,bool drawing){
    memset(s,0,sizeof *s);
    s->out=out;s->cap=cap;s->start=start;s->emit=emit;s->ctx=ctx;
    s->display_allowed=drawing;s->drawing=drawing;
}
int pato_chat_stream(const char *question,char *out,size_t cap,pato_sentence_fn emit,void *ctx) {
    if(!out||cap<2||!emit||!question||!*question)return -5;
    out[0]=0;
    if(!events||!(xEventGroupGetBits(events)&GOT_IP))return -3;
    if(claude_key[0])return claude_reply(question,out,cap,emit,ctx);
    pato_llm_stream *s=heap_caps_calloc(1,sizeof *s,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!s)return -4;
    const int64_t start=esp_timer_get_time();
    const bool drawing=pato_drawing_intent(question);
    prepare_llm(s,out,cap,emit,ctx,start,drawing);
    int http=llm_attempt(question,s,!drawing,false);
    if(!drawing&&!s->sent&&(http==400||http==404||http==429||http>=500||http<0)){
        prepare_llm(s,out,cap,emit,ctx,start,drawing);
        out[0]=0;
        http=llm_attempt(question,s,http!=400,http!=400);
    }
    // Fully relinquish the LLM TLS session before the audio worker starts.
    if(llm_conn){esp_http_client_cleanup(llm_conn);llm_conn=NULL;}
    if(http==200&&drawing){
        pato_scene scene;
        const bool valid=s->tool_seen&&s->tool_finish&&!s->tool_invalid&&
            !strcmp(s->tool_name,"mostrar_desenho")&&pato_drawing_parse(s->tool_arguments,&scene);
        http=valid&&pato_drawing_publish(&scene)?PATO_DRAW_ACTION:-5;
        out[0]=0;
        if(http==PATO_DRAW_ACTION)
            printf("PATO DRAW QUEUED seconds=%u shapes=%u\n",(unsigned)scene.seconds,(unsigned)scene.n);
        else puts("PATO DRAW INVALID");
    }
    if(http==200&&s->n>s->sent&&!llm_emit(s,s->n))http=-6;
    if(http==200&&strlen(question)<sizeof history[0].user&&s->n<sizeof history[0].answer){
        if(history_count==4){memmove(history,history+1,3*sizeof history[0]);--history_count;}
        scrub(&history[history_count],sizeof history[0]);
        memcpy(history[history_count].user,question,strlen(question)+1);
        memcpy(history[history_count].answer,out,s->n+1);
        ++history_count;
    }
    printf("PATO LLM STREAM http=%d model=%s ttft_ms=%lld first_sentence_ms=%lld usage_cost=%.9f cost_present=%d\n",
        http,s->resolved?s->resolved:"unknown",(long long)(s->ttft?(s->ttft-start)/1000:-1),
        (long long)(s->first?(s->first-start)/1000:-1),s->cost,s->have_cost);
    scrub(s,sizeof *s);free(s);
    return http;
}

void pato_llm_release_idle(void) {
    if(llm_conn){esp_http_client_cleanup(llm_conn);llm_conn=NULL;}
}
