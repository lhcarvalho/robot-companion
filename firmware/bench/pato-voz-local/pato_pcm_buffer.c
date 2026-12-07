#include "pato_voice_eq.h"
#include "pato_voice_order.h"
#include "pato_voice_chunks.h"
#include "pato_ab.h"
#include "pato_actions.h"
#include "pato_drawing.h"
#include <stdarg.h>
#include "pato_resample.h"
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "nvs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

enum { RATE_HZ = 48000, MAX_SECONDS = 32 };
static uint8_t *pcm;
static size_t used;
static const size_t cap = RATE_HZ * MAX_SECONDS * sizeof(int16_t);
static i2s_chan_handle_t out;
static gpio_num_t speaker;
static bool amp_seen;
static unsigned run_ab;
extern int pato_cloud_speak(const char *,int64_t,unsigned);
extern bool pato_cloud_transport_failed(void);
extern void pato_start_metric(const char *,int64_t);
static int16_t *raw_pcm;
static size_t raw_used;
enum {RAW_CAP=384000};
typedef int (*voice_cb)(short *, int, void *);
static voice_cb original_cb;
extern void espeak_SetSynthCallback(voice_cb cb);
extern int espeak_ng_GetSampleRate(void);
static int capture_and_forward(short *wav,int n,void *events){
    if(raw_pcm && wav && n>0){
        if((size_t)n>RAW_CAP-raw_used) return 1;
        memcpy(raw_pcm+raw_used,wav,n*sizeof(*wav));
        raw_used+=(size_t)n;
    }
    return original_cb?original_cb(wav,n,events):1;
}
void pato_set_capture_callback(voice_cb cb){
    original_cb=cb;
    espeak_SetSynthCallback(capture_and_forward);
}

extern const int16_t pato_reference_start[], pato_reference_end[];
static const char reference_phrase[]="Oi, eu sou o Pato. Hoje eu trouxe pão de queijo e suco de uva.";
static bool voice_profile_loaded;
static bool voice_local_only;

static bool local_voice_selected(void)
{
    if (!voice_profile_loaded) {
        uint8_t selected=0;
        nvs_handle_t nvs;
        if (nvs_open("pato_voice", NVS_READONLY, &nvs)==ESP_OK) {
            if (nvs_get_u8(nvs, "local_only", &selected)!=ESP_OK) selected=0;
            nvs_close(nvs);
        }
        voice_local_only=(selected==1);
        voice_profile_loaded=true;
    }
    return voice_local_only;
}

static bool set_local_voice(bool enabled)
{
    voice_local_only=enabled;
    voice_profile_loaded=true;
    nvs_handle_t nvs;
    esp_err_t err=nvs_open("pato_voice", NVS_READWRITE, &nvs);
    if (err==ESP_OK) {
        err=nvs_set_u8(nvs, "local_only", enabled?1:0);
        if (err==ESP_OK) err=nvs_commit(nvs);
        nvs_close(nvs);
    }
    printf("PATO VOICE MODE %s saved=%d\n",enabled?"local":"auto",err==ESP_OK);
    return err==ESP_OK;
}

extern int pato_chat_reply(const char *text, char *reply, size_t cap);
extern int pato_chat_stream(const char *,char *,size_t,bool (*)(void *,const char *,size_t),void *);
static bool speak_piece(const char *text,unsigned ab,bool pipeline);
extern void pato_audio_wait(void);
typedef struct { char text[384]; bool end,local; } sentence_job;
static QueueHandle_t voice_jobs;
static SemaphoreHandle_t voice_done,llm_gate;
extern void pato_llm_release_idle(void);
static bool skip_whole_reply;
static bool draw_action_pending;
/* Override just the final screen card for a validated display action;
   other snprintf call sites in the retained wake module are unchanged. */
int pato_wake_format(char *dst,size_t cap,const char *fmt,...){
    va_list a;
    va_start(a,fmt);
    int result;
    if(draw_action_pending&&!strcmp(fmt,"Ouvi:\n%s\n\nPato:\n%s")){
        draw_action_pending=false;
        if(cap)dst[0]=0;
        result=0;
    } else result=vsnprintf(dst,cap,fmt,a);
    va_end(a);
    return result;
}
static bool output_started;
static void voice_worker(void *unused) {
    (void)unused;
    for(;;){
        sentence_job job;
        if(xQueueReceive(voice_jobs,&job,portMAX_DELAY)!=pdTRUE)continue;
        if(job.end){pato_audio_wait();xSemaphoreGive(voice_done);continue;}
        output_started=true;
        if(!speak_piece(job.text,job.local?3:0,true))
            puts("PATO VOICE PHRASE OUTPUT ERROR");
        volatile char *p=job.text;
        for(size_t i=0;i<sizeof job.text;i++)p[i]=0;
    }
}
static bool voice_worker_ready(void) {
    if(voice_jobs)return true;
    voice_jobs=xQueueCreate(3,sizeof(sentence_job));
    voice_done=xSemaphoreCreateBinary();
    llm_gate=xSemaphoreCreateMutex();
    if(voice_jobs&&voice_done&&llm_gate&&xTaskCreate(voice_worker,"pato_voice",12288,NULL,3,NULL)==pdPASS)return true;
    if(voice_jobs)vQueueDelete(voice_jobs);
    if(voice_done)vSemaphoreDelete(voice_done);
    if(llm_gate)vSemaphoreDelete(llm_gate);
    voice_jobs=NULL;voice_done=NULL;llm_gate=NULL;
    return false;
}
static bool queue_sentence(void *ctx,const char *text,size_t len) {
    if(len>=sizeof ((sentence_job*)0)->text)return false;
    sentence_job j={.local=*(const bool*)ctx};
    size_t n=0;
    for(size_t i=0;i<len;){
        unsigned char c=(unsigned char)text[i++];
        // Drop astral code points (including most emoji), preserve accented PT-BR.
        if(c>=0xF0){while(i<len&&((unsigned char)text[i]&0xC0)==0x80)++i;continue;}
        if(c=='*'||c=='#'||c=='`'||c=='_')continue;
        j.text[n++]=(c=='\n'||c=='\r')?' ':c;
    }
    if(!n)return true;
    bool ok=true;
    for(size_t pos=0;pos<n;){
        while(pos<n&&pato_voice_space((unsigned char)j.text[pos]))++pos;
        if(pos==n)break;
        size_t count=pato_voice_chunk(j.text+pos,n-pos);
        sentence_job phrase={.local=j.local};
        memcpy(phrase.text,j.text+pos,count);
        if(xQueueSend(voice_jobs,&phrase,portMAX_DELAY)!=pdTRUE){ok=false;break;}
        pos+=count;
    }
    volatile char *p=j.text;
    for(size_t i=0;i<sizeof j.text;i++)p[i]=0;
    return ok;
}
extern bool pato_gemini_take_answer(char *,size_t);
int pato_diag_chat_reply(const char *text, char *reply, size_t cap)
{
    draw_action_pending=false;
    if(pato_gemini_take_answer(reply,cap)){
        skip_whole_reply=true;
        return 200;
    }
    run_ab=cap>=sizeof reference_phrase?pato_test_mode(text):0;
    if (run_ab==PATO_SET_VOICE_LOCAL || run_ab==PATO_SET_VOICE_AUTO) {
        const bool local=run_ab==PATO_SET_VOICE_LOCAL;
        const bool saved=set_local_voice(local);
        run_ab=3; /* Speak the confirmation locally in either mode. */
        snprintf(reply,cap,"%s%s",local?"Voz local ativada.":"Voz automática ativada.",
                 saved?"":" Só até reiniciar.");
        return 200;
    }
    skip_whole_reply=false;
    if (!run_ab) {
        if(!voice_worker_ready())return pato_chat_reply(text,reply,cap);
        const bool local=local_voice_selected();
        output_started=false;
        xSemaphoreTake(llm_gate,portMAX_DELAY);
        const int status=pato_chat_stream(text,reply,cap,queue_sentence,(void *)&local);
        xSemaphoreGive(llm_gate);
        sentence_job end={.end=true};
        xQueueSend(voice_jobs,&end,portMAX_DELAY);
        xSemaphoreTake(voice_done,portMAX_DELAY);
        if(status==PATO_DRAW_ACTION){
            skip_whole_reply=true;
            draw_action_pending=true;
            return 200;
        }
        skip_whole_reply=status==200&&output_started;
        if(status!=200&&!output_started)
            (void)speak_piece("Desculpa, pode repetir?",3,false);
        return status;
    }
    memcpy(reply,reference_phrase,sizeof reference_phrase);
    puts("PATO LOCAL TTS AB READY");
    return 200;
}

static bool append_reference(unsigned mode)
{
    const size_t pause=2*RATE_HZ, tail=RATE_HZ/4;
    const size_t refbytes=(uintptr_t)pato_reference_end-(uintptr_t)pato_reference_start;
    if (pause+tail>cap-used) return false;
    const size_t active=used;
    memset(pcm+used,0,pause);
    used+=pause;
    int16_t *ref=(int16_t *)(pcm+used);
    size_t outbytes=0;
    if(mode==2) {
        if(!raw_pcm || !raw_used) return false;
        const int fs=espeak_ng_GetSampleRate();
        outbytes=2*pato_resample(raw_pcm,raw_used,(unsigned)fs,ref,(cap-used-tail)/2);
    } else {
        if(!refbytes || (refbytes&1) || refbytes+tail>cap-used) return false;
        memcpy(ref,pato_reference_start,refbytes);
        outbytes=refbytes;
    }
    if(!outbytes) return false;
    used+=outbytes;
    memset(pcm+used,0,tail);
    used+=tail;
    float a=pato_voice_level((const int16_t *)pcm,active/2);
    float b=pato_voice_level(ref,outbytes/2);
    if(a>0 && b>0) {
        if(a>b) pato_scale_down((int16_t *)pcm,active/2,sqrtf(b/a));
        else if(b>a) pato_scale_down(ref,outbytes/2,sqrtf(a/b));
    }
    return true;
}


/* Entry point of the original voice generator. The retained build's writes
   are routed to the collector below, preserving every synthesized sample. */
extern bool pato_tts_generate_pcm(const char *text);

esp_err_t pato_collect_i2s(i2s_chan_handle_t tx, const void *data, size_t bytes,
                           size_t *written, uint32_t timeout_ms)
{
    (void)timeout_ms;
    if (written) *written = 0;
    if (!pcm || !tx || !data || (bytes & 1) || bytes > cap - used ||
        (out && out != tx)) return ESP_ERR_INVALID_SIZE;
    out = tx;
    memcpy(pcm + used, data, bytes);
    used += bytes;
    if (written) *written = bytes;
    return ESP_OK;
}

esp_err_t pato_defer_amp(gpio_num_t pin, uint32_t level)
{
    (void)level;
    speaker = pin;
    amp_seen = true;
    return ESP_OK;
}

/* Called by the conversation task, which already suppresses recognition
   throughout the call and for 500 ms afterward. */
bool pato_tts_speak(const char *text)
{
    if(skip_whole_reply){skip_whole_reply=false;return true;}
    const unsigned ab=run_ab;
    run_ab=false;
    return speak_piece(text,ab,false);
}
static bool speak_piece(const char *text,unsigned ab,bool pipeline)
{
    if (!text || !*text || pcm) return false;
    const int64_t started = esp_timer_get_time();
    if((ab==0 && !local_voice_selected()) || ab==4 || ab==5 || ab==6 || ab==7) {
        const unsigned flags=PATO_VOICE_KOKORO|PATO_VOICE_LIVE_FLAG|(pipeline?PATO_VOICE_PIPE_FLAG:0);
        int cloud=!ab?pato_cloud_speak(text,started,flags):pato_cloud_speak(text,started,ab);
        if(!pipeline&&!ab&&!cloud&&pato_cloud_transport_failed()&&llm_gate&&
            xSemaphoreTake(llm_gate,pdMS_TO_TICKS(5500))==pdTRUE){
            // Give TLS space on the Nano if the concurrent first attempt failed.
            // Never retry once the first samples have started to play.
            pato_llm_release_idle();
            puts("PATO TTS RETRY kokoro");
            cloud=pato_cloud_speak(text,started,flags);
            xSemaphoreGive(llm_gate);
        }
        if(cloud!=0) return cloud>0;
        if(pipeline&&!ab)puts("PATO VOICE PHRASE FALLBACK LOCAL");
    }
    pato_audio_wait();
    pcm = heap_caps_malloc(cap, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!pcm) {
        puts("PATO LOCAL TTS BUFFER ALLOC ERROR");
        return false;
    }
    used = 0;
    out = NULL;
    amp_seen = false;
    raw_used=0;
    if(ab==2) raw_pcm=heap_caps_malloc(RAW_CAP*sizeof(*raw_pcm),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    bool ok = (ab!=2 || raw_pcm) && pato_tts_generate_pcm(text) && out && amp_seen && used;
    if (ok && (ab==1 || ab==2)) ok=append_reference(ab);
    if(raw_pcm){heap_caps_free(raw_pcm);raw_pcm=NULL;}
    if (ok) {
        pato_voice_eq((int16_t *)pcm, used / sizeof(int16_t));
        printf("PATO LOCAL TTS BUFFER READY %u ms build=%lld ms\n",
               (unsigned)(used / (RATE_HZ * sizeof(int16_t) / 1000)),
               (long long)((esp_timer_get_time() - started) / 1000));
        size_t played = 0;
        ok = gpio_set_level(speaker, 1) == ESP_OK;
        if (ok) {
            vTaskDelay(pdMS_TO_TICKS(20));
            pato_start_metric("local",started);
            const uint32_t timeout_ms = (uint32_t)(used / 96) + 2000;
            ok = i2s_channel_write(out, pcm, used, &played, timeout_ms) == ESP_OK &&
                 played == used;
            /* The collected tail has 120 ms of zeros; the DMA ring is 30 ms. */
            vTaskDelay(pdMS_TO_TICKS(40));
            gpio_set_level(speaker, 0);
        }
    }
    /* User response is transient and never logged; release shortly after playback. */
    heap_caps_free(pcm);
    pcm = NULL;
    out = NULL;
    used = 0;
    return ok;
}

/* Mirror these values into the voice profile when rebuilding from source. */
extern int espeak_SetParameter(int parameter, int value, int relative);
int pato_approved_rhythm(int parameter, int value, int relative)
{
    enum { ESPEAK_RATE = 1, ESPEAK_WORDGAP = 7 };
    if (!relative && parameter == ESPEAK_RATE) value = 160;
    if (!relative && parameter == ESPEAK_WORDGAP) value = 1;
    return espeak_SetParameter(parameter, value, relative);
}
