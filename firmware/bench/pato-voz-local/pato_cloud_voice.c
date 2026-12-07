#include "pato_voice_order.h"
#include "pato_voice_chunks.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "cJSON.h"
#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_transport_ws.h"
#include "esp_transport_ssl.h"
#include "mbedtls/base64.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/message_buffer.h"
#include "freertos/semphr.h"

#define MODEL "hexgrad/kokoro-82m"
#define VOICE "pm_alex"
#define ROUTE "deepinfra/us"
enum { PREBUFFER=13230, BLOCK=512, MAX_BYTES=48*88200 };
extern char pato_voice_api_key[160];
extern bool pato_tts_engine_init(i2s_chan_handle_t, gpio_num_t);
extern int pato_stt_transcribe(const int16_t *,size_t,char *,size_t);
static i2s_chan_handle_t driver;
static gpio_num_t amp;
static int64_t turn_start;
static const int16_t zeros[480];
static esp_http_client_handle_t speech_conn;
static bool last_transport_failed;
bool pato_cloud_transport_failed(void){return last_transport_failed;}
extern void pato_llm_release_idle(void);
static void release_speech_idle(void){
    if(speech_conn){esp_http_client_cleanup(speech_conn);speech_conn=NULL;}
}

bool pato_tts_init(i2s_chan_handle_t ch,gpio_num_t pin) {
    driver=ch;
    amp=pin;
    return pato_tts_engine_init(ch,pin);
}
static int gemini_turn(const int16_t *,size_t,char *,size_t);
extern const char *pato_gemini_live_key(void);
int pato_timed_transcribe(const int16_t *audio,size_t n,char *text,size_t cap) {
    turn_start=esp_timer_get_time();
    if(pato_gemini_live_key()){
        release_speech_idle();
        pato_llm_release_idle();
        if(gemini_turn(audio,n,text,cap)==200)return 200;
        puts("PATO GEMINI LIVE FALLBACK");
    }
    if(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<45000){
        release_speech_idle();
        pato_llm_release_idle();
    }
    int status=pato_stt_transcribe(audio,n,text,cap);
    if(status==-4){
        release_speech_idle();
        pato_llm_release_idle();
        status=pato_stt_transcribe(audio,n,text,cap);
        printf("PATO STT RETRY %d\n",status);
    }
    return status;
}
void pato_start_metric(const char *mode,int64_t started){
    int64_t now=esp_timer_get_time();
    printf("PATO VOICE START %s text_ms=%lld capture_ms=%lld\n",mode,
           (long long)((now-started)/1000),(long long)(turn_start?(now-turn_start)/1000:-1));
}
typedef struct { bool accept_pcm; unsigned rate; } speech_headers;
static esp_err_t headers(esp_http_client_event_t *e){
    speech_headers *h=e->user_data;
    if(h && e->event_id==HTTP_EVENT_ON_HEADER && e->header_key && e->header_value &&
       !strcasecmp(e->header_key,"Content-Type")){
        const char *s=e->header_value;
        h->accept_pcm=!strncasecmp(s,"audio/pcm",9)&&strstr(s,h->rate==44100?"rate=44100":"rate=24000")&&strstr(s,"channels=1");
    }
    return ESP_OK;
}
static void wipe(void *p,size_t n){
    volatile unsigned char *x=p;
    while(n--) *x++=0;
}
static bool write_frames(const int16_t *p,size_t count){
    size_t wrote=0, n=count*sizeof(*p);
    return i2s_channel_write(driver,p,n,&wrote,2000)==ESP_OK&&wrote==n;
}
enum { PATO_AUDIO_RING=48*1024 };
static StaticMessageBuffer_t audio_ring_state;
static MessageBufferHandle_t audio_ring;
static TaskHandle_t audio_task;
static SemaphoreHandle_t audio_done;
static const char *audio_label;
static int64_t audio_started;
static atomic_bool audio_failed;
static bool audio_first;
static bool audio_in_flight; /* Only the producer task touches this flag. */
void pato_audio_wait(void) {
    if(audio_in_flight){xSemaphoreTake(audio_done,portMAX_DELAY);audio_in_flight=false;}
}
static void audio_writer(void *unused) {
    (void)unused;
    for(;;) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        int16_t samples[BLOCK+2];
        bool live=false;
        atomic_store(&audio_failed,false);
        audio_first=false;
        for(;;) {
            size_t n=xMessageBufferReceive(audio_ring,samples,sizeof samples,portMAX_DELAY);
            if(n==1)break;
            if(!n)continue;
            if(atomic_load(&audio_failed))continue;
            if(!live){
                if(gpio_set_level(amp,1)!=ESP_OK){atomic_store(&audio_failed,true);continue;}
                live=true;
                vTaskDelay(pdMS_TO_TICKS(20));
                pato_start_metric(audio_label,audio_started);
                audio_first=true;
            }
            if((n&1)||!write_frames(samples,n/2))atomic_store(&audio_failed,true);
        }
        if(live){
            for(unsigned i=0;i<8;i++)if(!write_frames(zeros,sizeof zeros/sizeof *zeros))break;
            vTaskDelay(pdMS_TO_TICKS(40));
            gpio_set_level(amp,0);
        }
        wipe(samples,sizeof samples);
        xSemaphoreGive(audio_done);
    }
}
static bool audio_prepare(void) {
    if(audio_task)return true;
    uint8_t *buf=heap_caps_malloc(PATO_AUDIO_RING,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!buf)return false;
    audio_ring=xMessageBufferCreateStatic(PATO_AUDIO_RING,buf,&audio_ring_state);
    audio_done=xSemaphoreCreateBinary();
    if(audio_ring&&audio_done&&xTaskCreate(audio_writer,"pato_i2s",4096,NULL,4,&audio_task)==pdPASS)return true;
    if(audio_ring)vMessageBufferDelete(audio_ring);
    if(audio_done)vSemaphoreDelete(audio_done);
    free(buf);
    audio_ring=NULL;audio_done=NULL;audio_task=NULL;
    return false;
}
static bool queue_frames(const int16_t *p,size_t count){
    const size_t n=count*sizeof(*p);
    return !atomic_load(&audio_failed)&&xMessageBufferSend(audio_ring,p,n,pdMS_TO_TICKS(2500))==n;
}
typedef struct {
    int16_t up[BLOCK+2];
    int16_t last;
    unsigned lo,rate,phase;
    bool have_lo;
    bool have_last;
} pm_state;
static bool push_pcm(pm_state *s,const uint8_t *data,size_t n) {
    size_t used=0;
    for(size_t i=0;i<n;i++){
        if(!s->have_lo){s->lo=data[i];s->have_lo=true;continue;}
        int32_t sample=(int16_t)(s->lo|((unsigned)data[i]<<8));
        // Attenuate to leave headroom on the same speaker.
        sample=sample*4/5;
        if(s->rate==44100){
            if(s->have_last){
                while(s->phase<48000){
                    const int32_t v=s->last+(int32_t)(((int64_t)sample-s->last)*s->phase/48000);
                    s->up[used++]=(int16_t)v;
                    s->phase+=44100;
                }
                s->phase-=48000;
            }
        }else{
            s->up[used++]=(int16_t)(s->have_last?((int32_t)s->last+sample)/2:sample);
            s->up[used++]=(int16_t)sample;
        }
        s->last=(int16_t)sample;
        s->have_last=true;
        s->have_lo=false;
    }
    return !used||queue_frames(s->up,used);
}

/* 1: success; 0: nothing played, safe to fall back; -1: interrupted after start. */
int pato_cloud_speak(const char *text,int64_t started,unsigned mode) {
    last_transport_failed=false;
    const char *phase="allocation";
    esp_err_t transport_error=ESP_OK;
    const bool live=(mode&PATO_VOICE_LIVE_FLAG)!=0;
    const bool pipeline=(mode&PATO_VOICE_PIPE_FLAG)!=0;
    const bool buffered=live&&pipeline; /* Normal conversation commits one full phrase at a time. */
    mode &= ~(PATO_VOICE_LIVE_FLAG|PATO_VOICE_PIPE_FLAG);
    const bool gemini=mode==PATO_VOICE_GEMINI, fish=mode==PATO_VOICE_FISH, heygen=mode==PATO_VOICE_HEYGEN;
    const bool free_demo=fish||heygen;
    const int64_t attempt_start=esp_timer_get_time();
    const char *label=heygen?"heygen":fish?"fish":gemini?"gemini":"kokoro";
    const size_t pre=free_demo?13230:7200;
    // Demo commands keep a fixed sentence; the ordered conversation uses only its answer text.
    if(free_demo&&!live) text="Oi, eu sou o Pato. Hoje eu trouxe pão de queijo e suco de uva.";
    uint8_t *first=heap_caps_malloc(PREBUFFER,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    pm_state *s=calloc(1,sizeof(*s));
    int result=0, http=0;
    bool pending_audio=false;
    enum { PHRASE_CAP=1200000 };
    size_t total=0;
    uint8_t *phrase=NULL;
    cJSON *j=cJSON_CreateObject();
    char *body=NULL;
    char auth[168]={0};
    speech_headers h={.rate=free_demo?44100:24000};
    esp_http_client_handle_t client=NULL;
    if(!text||!*text||!driver||!pato_voice_api_key[0]||!first||!s||!j) goto done;
    s->rate=h.rate;
    cJSON *p=cJSON_AddObjectToObject(j,"provider");
    const char *model=heygen?"heygen/heygen-voice-1-turbo:free":fish?"fish-audio/s3-pro:free":gemini?"google/gemini-3.8-flash-lite-tts":MODEL;
    const char *voice=heygen?"nadine":gemini?"Puck":live?"pf_dora":VOICE;
    if(!p)goto done;
    if(gemini) {
        if(!cJSON_AddStringToObject(p,"sort","latency"))goto done;
    } else {
        cJSON *only=cJSON_AddArrayToObject(p,"only");
        cJSON *route=only?cJSON_CreateString(heygen?"heygen":fish?"fish-audio":ROUTE):NULL;
        if(!route)goto done;
        cJSON_AddItemToArray(only,route);
        if(!cJSON_AddBoolToObject(p,"allow_fallbacks",false))goto done;
    }
    if(!cJSON_AddBoolToObject(p,"zdr",!free_demo)||!cJSON_AddStringToObject(p,"data_collection",free_demo?"allow":"deny")||
       !cJSON_AddStringToObject(j,"model",model)||
       (!fish&&!cJSON_AddStringToObject(j,"voice",voice))||!cJSON_AddStringToObject(j,"response_format","pcm")||
       !cJSON_AddStringToObject(j,"stream_format","audio")||!cJSON_AddStringToObject(j,"input",text))goto done;
    body=cJSON_PrintUnformatted(j);
    if(!body) goto done;
    const esp_http_client_config_t cfg={.url="https://openrouter.ai/api/v1/audio/speech",
       .method=HTTP_METHOD_POST,.timeout_ms=5000,.keep_alive_enable=true,.disable_auto_redirect=true,
       .crt_bundle_attach=esp_crt_bundle_attach,.event_handler=headers,.user_data=&h,
       .buffer_size=2048,.buffer_size_tx=2048};
    phase="init";
    if(!speech_conn)speech_conn=esp_http_client_init(&cfg);
    client=speech_conn;
    if(!client||esp_http_client_set_user_data(client,&h)!=ESP_OK||
       esp_http_client_set_timeout_ms(client,5000)!=ESP_OK)goto done;
    snprintf(auth,sizeof auth,"Bearer %s",pato_voice_api_key);
    if(esp_http_client_set_header(client,"Authorization",auth)!=ESP_OK||
       esp_http_client_set_header(client,"Content-Type","application/json")!=ESP_OK||
       esp_http_client_set_header(client,"Accept-Encoding","identity")!=ESP_OK)goto done;
    phase="connect";
    transport_error=esp_http_client_open(client,strlen(body));
    if(transport_error!=ESP_OK){last_transport_failed=true;goto done;}
    phase="write";
    if(esp_http_client_write(client,body,strlen(body))!=(int)strlen(body)){last_transport_failed=true;goto done;}
    phase="headers";
    (void)esp_http_client_fetch_headers(client);
    http=esp_http_client_get_status_code(client);
    if(http<=0)last_transport_failed=true;
    if(http!=200||!h.accept_pcm)goto done;
    if(buffered){
        phase="phrase_download";
        phrase=heap_caps_malloc(PHRASE_CAP,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(!phrase)goto done;
        const int64_t deadline=attempt_start+20000000;
        for(;;){
            const int64_t left=(deadline-esp_timer_get_time())/1000;
            if(left<=0)goto done;
            const size_t room=PHRASE_CAP-total;
            esp_http_client_set_timeout_ms(client,left<6000?(int)left:6000);
            // The HTTP parser may report complete with bytes still cached by
            // fetch_headers; read the cache before accepting the phrase.
            int n=esp_http_client_read(client,room?(char*)phrase+total:(char*)first,
                                      room?(room<BLOCK?room:BLOCK):1);
            if(n==-ESP_ERR_HTTP_EAGAIN){vTaskDelay(1);continue;}
            if(n<0||(!room&&n>0))goto done;
            if(!n){
                if(esp_http_client_is_complete_data_received(client))break;
                vTaskDelay(1);
                continue;
            }
            if(!total)printf("PATO TTS FIRST_BYTE %s ttfb_ms=%lld\n",label,
                (long long)((esp_timer_get_time()-attempt_start)/1000));
            total+=(size_t)n;
        }
        if(!pato_pcm_complete(total,PHRASE_CAP,esp_http_client_is_complete_data_received(client)))goto done;
        phase="phrase_play";
        if(!audio_prepare())goto done;
        pato_audio_wait();
        audio_label=label;
        audio_started=started;
        atomic_store(&audio_failed,false);
        pending_audio=true;
        audio_in_flight=true;
        xTaskNotifyGive(audio_task);
        for(size_t i=0;i<total;i+=BLOCK){
            const size_t n=total-i;
            if(!push_pcm(s,phrase+i,n<BLOCK?n:BLOCK))goto done;
        }
        if(!s->have_lo)result=1;
        goto done;
    }
    phase="audio";
    while(total<pre){
        int64_t remaining=5000-(esp_timer_get_time()-attempt_start)/1000;
        if(remaining<=0)goto done;
        esp_http_client_set_timeout_ms(client,(int)remaining);
        int n=esp_http_client_read(client,(char*)first+total,total?pre-total:1);
        if(n<0)goto done;
        if(n==0)break;
        if(!total)printf("PATO TTS FIRST_BYTE %s ttfb_ms=%lld\n",label,
            (long long)((esp_timer_get_time()-attempt_start)/1000));
        total+=(size_t)n;
    }
    esp_http_client_set_timeout_ms(client,5000);
    if(!total||(total<pre&&(!esp_http_client_is_complete_data_received(client)||total%2)))goto done;
    if(!audio_prepare())goto done;
    // The second request can fill its first buffer while the first phrase
    // drains. It cannot start a second writer or overtake the first phrase.
    pato_audio_wait();
    audio_label=label;
    audio_started=started;
    atomic_store(&audio_failed,false);
    pending_audio=true;
    audio_in_flight=true;
    xTaskNotifyGive(audio_task);
    for(size_t i=0;i<total;i+=BLOCK){
        size_t n=total-i;
        if(!push_pcm(s,first+i,n<BLOCK?n:BLOCK))goto done;
    }
    while(total<MAX_BYTES){
        int n=esp_http_client_read(client,(char*)first,BLOCK);
        if(n<0)goto done;
        if(n==0)break;
        total+=(size_t)n;
        if(!push_pcm(s,first,(size_t)n))goto done;
    }
    if(total<MAX_BYTES&&!s->have_lo&&esp_http_client_is_complete_data_received(client))result=1;
done:
    if(pending_audio){
        const unsigned char end=0;
        xMessageBufferSend(audio_ring,&end,1,portMAX_DELAY);
        if(!pipeline||buffered||result!=1) {
            pato_audio_wait();
            if(atomic_load(&audio_failed)||result!=1)result=audio_first?-1:0;
            else if(!audio_first)result=0;
        }
    }
    if(result!=1){
        int detail=0,flags=0;
        esp_err_t tls=client?esp_http_client_get_and_clear_last_tls_error(client,&detail,&flags):ESP_OK;
        printf("PATO TTS DIAG phase=%s err=%d tls=%d detail=%d heap=%u largest=%u\n",
            phase,(int)transport_error,(int)tls,detail,
            (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
            (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    }
    printf("PATO VOICE CLOUD END %s http=%d bytes=%u result=%d elapsed_ms=%lld\n",label,http,(unsigned)total,result,
           (long long)((esp_timer_get_time()-attempt_start)/1000));
    if(client){
        if(result==1){
            esp_http_client_set_user_data(client,NULL);
            esp_http_client_delete_header(client,"Authorization");
        }else{
            esp_http_client_cleanup(client);
            speech_conn=NULL;
        }
    }
    wipe(auth,sizeof auth);
    if(body){wipe(body,strlen(body));cJSON_free(body);}
    if(j){ char *t=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(j,"input"));if(t)wipe(t,strlen(t));cJSON_Delete(j);}
    if(phrase){wipe(phrase,total);free(phrase);}
    if(first){wipe(first,PREBUFFER);free(first);}
    if(s){wipe(s,sizeof *s);free(s);}
    return result;
}

#include "pato_gemini_live.inc"
