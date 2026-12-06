/*
 * SPDX-License-Identifier: Apache-2.0
 * ES8311 register values: Waveshare ESP32-P4-NANO-WIFI6-DB
 * examples/Arduino/i2s/ES8311.cpp, originally following Espressif esp_codec_dev.
 * No input audio is saved or transmitted.
 */
#include <stdint.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_afe_sr_models.h"
#include "esp_wn_iface.h"
#include "esp_wn_models.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "model_path.h"
#include "listen_logic.h"
#include "pato_eyes.h"
#include "pato_record.h"
#include "pato_text.h"
#include "pato_font.h"
#include "freertos/queue.h"

bool pato_stt_connect(void);
int pato_stt_transcribe(const int16_t *,size_t,char *,size_t);
int pato_chat_reply(const char *,char *,size_t);
#define PATO_SCREEN_TEXT_CAP (PATO_TEXT_CAP+420)
static QueueHandle_t text_queue;
static TaskHandle_t stt_task_handle;
static atomic_bool stt_busy,stt_connected;

static void text_publish(const char *message) {
    char copy[PATO_SCREEN_TEXT_CAP]={0};
    snprintf(copy,sizeof copy,"%s",message);
    xQueueOverwrite(text_queue,copy);
}
#include "pato_touch.h"
#include "driver/touch_sens.h"
#include "soc/touch_sensor_channel.h"

#define AMP_GPIO GPIO_NUM_53
#define PCM_RATE 48000
#define N_TAPS 25

extern const uint8_t model_bin_start[] asm("_binary_srmodels_bin_start");
static i2s_chan_handle_t rx, tx;
static uint8_t lcd_line[480] __attribute__((aligned(4)));
static spi_device_handle_t lcd;
static int16_t history[N_TAPS];
static unsigned hist_pos;
static const int16_t filter[N_TAPS]={-32,31,136,226,125,-306,-912,-1143,-314,1862,4876,7536,8597,7536,4876,1862,-314,-1143,-912,-306,125,226,136,31,-32};
static const uint8_t codec_config[][2]={
    {0x0D,0xFA},{0x44,0x08},{0x44,0x08},{0x01,0x30},{0x02,0x00},
    {0x03,0x10},{0x16,0x24},{0x04,0x10},{0x05,0x00},{0x0B,0x00},
    {0x0C,0x00},{0x10,0x1F},{0x11,0x7F},{0x00,0x80},{0x01,0x3F},
    {0x06,0x00},{0x13,0x10},{0x1B,0x0A},{0x1C,0x6A},{0x44,0x08},
    {0x02,0x00},{0x03,0x10},{0x04,0x10},{0x05,0x00},{0x06,0x03},
    {0x07,0x00},{0x08,0xFF},{0x09,0x0C},{0x0A,0x0C},{0x16,0x04},
    {0x17,0xBF},{0x0E,0x02},{0x12,0x00},{0x14,0x1A},{0x0D,0x01},
    {0x15,0x40},{0x37,0x08},{0x45,0x00},{0x32,0xB0},
};
#define TRY(op) do { esp_err_t err=(op); if (err!=ESP_OK) { \
    printf("PATO WAKE ERROR %s %s\n", #op,esp_err_to_name(err)); return err; \
} } while (0)

static esp_err_t audio_start(void) {
    gpio_config_t amp={.pin_bit_mask=(1ULL<<AMP_GPIO),.mode=GPIO_MODE_OUTPUT};
    TRY(gpio_config(&amp)); TRY(gpio_set_level(AMP_GPIO,0));
    i2s_chan_config_t ch=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
    TRY(i2s_new_channel(&ch,&tx,&rx));
    i2s_std_config_t std={
        .clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(PCM_RATE),
        .slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_MONO),
        .gpio_cfg={.mclk=GPIO_NUM_13,.bclk=GPIO_NUM_12,.ws=GPIO_NUM_10,
                   .dout=GPIO_NUM_9,.din=GPIO_NUM_11},
    };
    std.slot_cfg.slot_mask=I2S_STD_SLOT_LEFT;
    TRY(i2s_channel_init_std_mode(tx,&std));
    TRY(i2s_channel_init_std_mode(rx,&std));
    TRY(i2s_channel_enable(tx));
    TRY(i2s_channel_enable(rx));
    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t bus_cfg={.i2c_port=0,.sda_io_num=GPIO_NUM_7,.scl_io_num=GPIO_NUM_8,
        .clk_source=I2C_CLK_SRC_DEFAULT,.glitch_ignore_cnt=7,.flags.enable_internal_pullup=true};
    TRY(i2c_new_master_bus(&bus_cfg,&bus));
    i2c_master_dev_handle_t codec;
    i2c_device_config_t dev={.dev_addr_length=I2C_ADDR_BIT_LEN_7,.device_address=0x18,.scl_speed_hz=400000};
    TRY(i2c_master_bus_add_device(bus,&dev,&codec));
    for(size_t i=0;i<sizeof codec_config/sizeof codec_config[0];i++){
        TRY(i2c_master_transmit(codec,codec_config[i],2,100));
    }
    const uint8_t mute=0x31;
    uint8_t tx_reg[2]={0x31,0};
    TRY(i2c_master_transmit_receive(codec,&mute,1,&tx_reg[1],1,100));
    tx_reg[1]&=0x9f;
    TRY(i2c_master_transmit(codec,tx_reg,2,100));
    return ESP_OK;
}

/* LCD wiring and panel bring-up follow the existing Pato SPI eye sketch. */
#define LCD_DC GPIO_NUM_23
#define LCD_RESET GPIO_NUM_4
static esp_err_t lcd_bytes(bool is_data,const uint8_t *buf,size_t n) {
    gpio_set_level(LCD_DC,is_data);
    spi_transaction_t op={.length=n*8,.tx_buffer=buf};
    if(n<=4){
        op.flags=SPI_TRANS_USE_TXDATA;
        for(size_t k=0;k<n;k++) op.tx_data[k]=buf[k];
    }
    return spi_device_polling_transmit(lcd,&op);
}
static esp_err_t lcd_cmd(uint8_t cmd,const uint8_t *data,size_t n) {
    esp_err_t e=lcd_bytes(false,&cmd,1);
    return e==ESP_OK && n ? lcd_bytes(true,data,n) : e;
}
static esp_err_t lcd_single(uint8_t cmd,uint8_t value) {
    return lcd_cmd(cmd,&value,1);
}
static esp_err_t lcd_start(void) {
    gpio_config_t pins={.pin_bit_mask=(1ULL<<LCD_DC)|(1ULL<<LCD_RESET),.mode=GPIO_MODE_OUTPUT};
    TRY(gpio_config(&pins));
    spi_bus_config_t bus={.mosi_io_num=32,.miso_io_num=-1,.sclk_io_num=33,
        .quadwp_io_num=-1,.quadhd_io_num=-1,.max_transfer_sz=512};
    TRY(spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_CH_AUTO));
    spi_device_interface_config_t dev={.clock_speed_hz=8000000,.mode=0,.spics_io_num=22,.queue_size=1};
    TRY(spi_bus_add_device(SPI2_HOST,&dev,&lcd));
    TRY(gpio_set_level(LCD_RESET,0)); vTaskDelay(pdMS_TO_TICKS(35));
    TRY(gpio_set_level(LCD_RESET,1)); vTaskDelay(pdMS_TO_TICKS(150));
    TRY(lcd_cmd(0x01,NULL,0)); vTaskDelay(pdMS_TO_TICKS(150));
    TRY(lcd_cmd(0x11,NULL,0)); vTaskDelay(pdMS_TO_TICKS(150));
    TRY(lcd_single(0x36,0)); TRY(lcd_single(0x3a,0x55));
    const uint8_t porch[]={0x0c,0x0c,0,0x33,0x33}, power[]={0xa4,0xa1};
    TRY(lcd_cmd(0xb2,porch,sizeof porch));
    TRY(lcd_single(0xb7,0x35)); TRY(lcd_single(0xbb,0x19)); TRY(lcd_single(0xc0,0x2c));
    TRY(lcd_single(0xc2,1)); TRY(lcd_single(0xc3,0x12)); TRY(lcd_single(0xc4,0x20));
    TRY(lcd_single(0xc6,0x0f)); TRY(lcd_cmd(0xd0,power,sizeof power));
    TRY(lcd_cmd(0x21,NULL,0)); TRY(lcd_cmd(0x13,NULL,0));
    TRY(lcd_cmd(0x29,NULL,0)); vTaskDelay(pdMS_TO_TICKS(120));
    return ESP_OK;
}
static esp_err_t lcd_color(uint16_t rgb565) {
    const uint8_t x[]={0,0,0,239},y[]={0,0,1,63};
    TRY(lcd_cmd(0x2a,x,sizeof x)); TRY(lcd_cmd(0x2b,y,sizeof y));
    TRY(lcd_cmd(0x2c,NULL,0));
    for(int i=0;i<240;i++){lcd_line[2*i]=(uint8_t)(rgb565>>8);lcd_line[2*i+1]=(uint8_t)rgb565;}
    for(int row=0;row<320;row++) TRY(lcd_bytes(true,lcd_line,sizeof lcd_line));
    return ESP_OK;
}
static atomic_bool eyes_listening;
static uint16_t last_eye[2][PATO_EYE_H][PATO_EYE_W];
static uint16_t composed_eye[PATO_EYE_W];
static uint8_t eye_tx[PATO_EYE_W*2] __attribute__((aligned(4)));
static esp_err_t lcd_window(int x0,int y0,int x1,int y1) {
    const uint8_t x[]={x0>>8,x0,x1>>8,x1};
    const uint8_t y[]={y0>>8,y0,y1>>8,y1};
    TRY(lcd_cmd(0x2a,x,sizeof x));
    TRY(lcd_cmd(0x2b,y,sizeof y));
    return lcd_cmd(0x2c,NULL,0);
}
/* Use the same landscape mapping as the verified Arduino eye sketch.
 * In native MADCTL=0, a logical horizontal span runs down a RAM column. */
static esp_err_t face_span(int x0,int x1,int y) {
    return lcd_window(y,x0,y,x1);
}
static esp_err_t text_draw(const pato_text_page_t *p) {
    static uint8_t pixels[PATO_TEXT_COLS*24] __attribute__((aligned(4)));
    const int width=PATO_TEXT_COLS*12,x0=(320-width)/2;
    const uint16_t ink=eye_rgb(230,247,247);
    for(int y=0;y<PATO_TEXT_ROWS*20;y++){
        for(int col=0;col<PATO_TEXT_COLS;col++){
            const uint8_t bits=pato_glyph_row(p->cells[y/20][col],(y%20)/2);
            for(int x=0;x<12;x++){
                const uint16_t color=x<10 && (bits&(1u<<(4-x/2)))?ink:0;
                const int i=2*pato_text_wire_x(col*12+x,width);
                pixels[i]=(uint8_t)(color>>8);pixels[i+1]=(uint8_t)color;
            }
        }
        TRY(face_span(x0,x0+width-1,y+2));
        TRY(lcd_bytes(true,pixels,sizeof pixels));
    }
    return ESP_OK;
}
static esp_err_t eyes_status(bool listening) {
    const uint16_t ink=listening?eye_rgb(66,219,142):eye_rgb(52,104,165);
    // A short colored dash stays visible without changing the character's eye color.
    for(int x=0;x<22;x++){
        eye_tx[2*x]=(uint8_t)(ink>>8);
        eye_tx[2*x+1]=(uint8_t)ink;
    }
    for(int y=193;y<=197;y++) {
        TRY(face_span(149,170,y));
        TRY(lcd_bytes(true,eye_tx,44));
    }
    return ESP_OK;
}
static esp_err_t eyes_draw(int attentive,int open,int gx,int gy) {
    const int x0[2]={57,191}, y0=66;
    for(int e=0;e<2;e++){
        for(int y=0;y<PATO_EYE_H;y++){
            uint16_t *previous=last_eye[e][y];
            int first=PATO_EYE_W,last=-1;
            for(int x=0;x<PATO_EYE_W;x++){
                const uint16_t color=pato_eye_pixel(x-36,y-52,attentive,open,gx,gy);
                composed_eye[x]=color;
                if(color!=previous[x]){
                    if(x<first)first=x;
                    last=x;
                }
            }
            if(last<0)continue;
            int n=0;
            for(int x=first;x<=last;x++){
                const uint16_t color=composed_eye[x];
                eye_tx[n++]=(uint8_t)(color>>8);
                eye_tx[n++]=(uint8_t)color;
            }
            TRY(face_span(x0[e]+first,x0[e]+last,y0+y));
            TRY(lcd_bytes(true,eye_tx,n));
            for(int x=first;x<=last;x++) previous[x]=composed_eye[x];
        }
    }
    return ESP_OK;
}
static int ease_to(int pos,int target) {
    const int d=target-pos;
    const int step=d/3;
    return pos+(step?step:(d>0?1:d<0?-1:0));
}
static int smoothstep(int elapsed,int duration) {
    if(elapsed<=0)return 0;
    if(elapsed>=duration)return 256;
    const int q=elapsed*256/duration;
    return q*q*(768-2*q)/65536;
}
static uint32_t eyes_rng(uint32_t *state) {
    *state=*state*1664525u+1013904223u;
    return *state;
}

static atomic_uint touch_state;
enum { TOUCH_NEAR=1, TOUCH_PRESSED=2 };
static void touch_task(void *unused) {
    static touch_sensor_sample_config_t sample[]={TOUCH_SENSOR_V3_DEFAULT_SAMPLE_CONFIG(1,1,1)};
    const touch_sensor_config_t config=TOUCH_SENSOR_DEFAULT_BASIC_CONFIG(1,sample);
    const touch_channel_config_t chan={.active_thresh={1000}};
    touch_sensor_handle_t sensor;
    touch_channel_handle_t channel;
    esp_err_t err=touch_sensor_new_controller(&config,&sensor);
    if (err==ESP_OK) err=touch_sensor_new_channel(sensor,TOUCH_PAD_GPIO2_CHANNEL,&chan,&channel);
    if (err==ESP_OK) err=touch_sensor_enable(sensor);
    if (err==ESP_OK) err=touch_sensor_start_continuous_scanning(sensor);
    if (err!=ESP_OK) {
        printf("PATO TOUCH ERROR %s\n",esp_err_to_name(err));
        vTaskDelete(NULL);
        return;
    }
    puts("PATO TOUCH READY GPIO2");
    pato_touch_t s={.base_q8=2300*256};
    const int64_t boot=esp_timer_get_time();
    TickType_t tick=xTaskGetTickCount();
    unsigned previous=0;
    for(;;) {
        uint32_t value=0;
        if (touch_channel_read_data(channel,TOUCH_CHAN_DATA_TYPE_SMOOTH,&value)!=ESP_OK) value=0;
        pato_touch_sample(&s,value,esp_timer_get_time()-boot<650000);
        const unsigned flags=(s.near?TOUCH_NEAR:0)|(s.pressed?TOUCH_PRESSED:0);
        if (flags!=previous) {
            atomic_store(&touch_state,flags);
            if ((flags^previous)&TOUCH_NEAR) puts(s.near?"PATO TOUCH NEAR":"PATO TOUCH FAR");
            if ((flags^previous)&TOUCH_PRESSED) puts(s.pressed?"PATO TOUCH PRESS":"PATO TOUCH RELEASE");
            previous=flags;
        }
        vTaskDelayUntil(&tick,pdMS_TO_TICKS(20));
    }
}

static void eyes_task(void *unused) {
    TickType_t tick=xTaskGetTickCount();
    int64_t now=esp_timer_get_time()/1000;
    int64_t move_at=now+800, blink_at=now+2400;
    int gx=0,gy=0,target_x=0,target_y=0, attentive=0;
    bool last_mode=false,was_pressed=false;
    int touch_open=256,touch_from=256;
    int64_t touch_at=now;
    uint32_t seed=0x0b1a3d11u;
    char screen_text[PATO_SCREEN_TEXT_CAP]={0};
    pato_text_page_t screen_page={0};
    int64_t text_until=0,next_page=0;
    if(eyes_status(false)!=ESP_OK){puts("PATO EYES ERROR INDICATOR");vTaskDelete(NULL);return;}
    for(;;){
        now=esp_timer_get_time()/1000;
        const bool active=atomic_load(&eyes_listening);
        const unsigned touch=atomic_load(&touch_state);
        const bool pressed=(touch&TOUCH_PRESSED)!=0;
        if(pressed!=was_pressed) {
            was_pressed=pressed;
            touch_at=now;
            touch_from=touch_open;
            blink_at=now+2400;
        }
        const int touch_target=pressed?0:256;
        const int touch_ms=pressed?180:330;
        touch_open=now-touch_at>=touch_ms?touch_target:
            touch_from+(touch_target-touch_from)*smoothstep((int)(now-touch_at),touch_ms)/256;
        bool redraw=false;
        if(xQueueReceive(text_queue,screen_text,0)==pdTRUE){
            screen_page=pato_text_page(screen_text,0);
            text_until=screen_page.next?0:now+18000;next_page=now+5200;redraw=true;
        }
        if((active&&!last_mode) || (text_until && now>=text_until)){
            if(screen_text[0]){memset(screen_text,0,sizeof screen_text);screen_page=(pato_text_page_t){0};redraw=true;}
            text_until=0;
        }else if(screen_page.next && now>=next_page){
            screen_page=pato_text_page(screen_text,screen_page.next);
            next_page=now+5200;redraw=true;
        }
        if(redraw && screen_text[0] && !screen_page.next && !text_until)text_until=now+18000;
        if(redraw&&text_draw(&screen_page)!=ESP_OK)puts("PATO STT DISPLAY ERROR");
        if(active!=last_mode){
            if(eyes_status(active)!=ESP_OK){puts("PATO EYES ERROR INDICATOR");vTaskDelete(NULL);return;}
            last_mode=active;
            target_x=0;target_y=0;
            move_at=now+500;
            if(blink_at>now && blink_at-now<400)blink_at=now+550;
            puts(active?"PATO EYES LISTENING":"PATO EYES REST");
        }
        if(now>=move_at){
            const uint32_t r=eyes_rng(&seed);
            const int range=active?2:4;
            target_x=((int)(r%(2*range+1))-range)*256;
            target_y=((int)((r>>12)%3)-1)*256;
            move_at=now+900+(r>>16)%1700;
        }
        gx=ease_to(gx,target_x);
        gy=ease_to(gy,target_y);
        attentive=ease_to(attentive,active?256:0);
        int open=256;
        if(now>=blink_at){
            const int dt=(int)(now-blink_at);
            if(dt<75)open=256-smoothstep(dt,75);
            else if(dt<95)open=0;
            else if(dt<185)open=smoothstep(dt-95,90);
            else blink_at=now+(active?3200:2500)+eyes_rng(&seed)%2400;
        }
        if(pressed) blink_at=now+2400;
        const int look_y=gy/256+((touch&TOUCH_NEAR) && !active && !pressed?-4:0);
        if(eyes_draw(attentive,pato_compose_lids(open,touch_open),gx/256,look_y)!=ESP_OK){
            puts("PATO EYES ERROR RENDER");vTaskDelete(NULL);return;
        }
        vTaskDelayUntil(&tick,pdMS_TO_TICKS(32));
    }
}

static int16_t reduce(const int16_t *in) {
    for (int i=0;i<3;i++) {
        history[hist_pos]=in[i];
        hist_pos=(hist_pos+1)%N_TAPS;
    }
    int32_t total=0;
    for (int i=0;i<N_TAPS;i++)
        total+=(int32_t)filter[i]*history[(hist_pos+i)%N_TAPS];
    int32_t boosted=(total/32768)*4;
    if(boosted>32767) boosted=32767;
    if(boosted<-32768) boosted=-32768;
    return (int16_t)boosted;
}

static const esp_afe_sr_iface_t *afe;
static esp_afe_sr_data_t *afe_state;
static TaskHandle_t listener;
static atomic_bool latest_vad;
static void inspect_audio(void *arg) {
    for (;;) {
        afe_fetch_result_t *r=afe->fetch(afe_state);
        if(r && r->ret_value==ESP_OK) {
            atomic_store(&latest_vad,r->vad_state==VAD_SPEECH);
            if(r->wakeup_state==WAKENET_DETECTED) xTaskNotifyGive(listener);
        } else {
            atomic_store(&latest_vad,false);
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}

static void stt_worker(void *arg) {
    pato_record_t *rec=arg;
    atomic_store(&stt_connected,pato_stt_connect());
    for(;;){
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        char result[PATO_TEXT_CAP]={0};
        const int status=pato_stt_transcribe(rec->pcm,rec->count,result,sizeof result);
        pato_record_wipe(rec);
        if(status==200){
            char card[PATO_SCREEN_TEXT_CAP]={0},answer[384]={0};
            snprintf(card,sizeof card,"Ouvi:\n%s\n\nPensando...",result);
            text_publish(card);
            const int chat_status=pato_chat_reply(result,answer,sizeof answer);
            if(chat_status==200)snprintf(card,sizeof card,"Ouvi:\n%s\n\nPato:\n%s",result,answer);
            else snprintf(card,sizeof card,"Ouvi:\n%s\n\nPato: sem resposta.",result);
            text_publish(card);
            volatile char *a=answer,*c=card;
            for(size_t i=0;i<sizeof answer;i++)a[i]=0;
            for(size_t i=0;i<sizeof card;i++)c[i]=0;
        }
        else if(status==-3)text_publish("Wi-Fi indisponível.");
        else if(status==401||status==403)text_publish("Confira a chave da API.");
        else if(status==429)text_publish("Limite da API.");
        else if(status==404)text_publish("Sem rota de transcrição.");
        else text_publish("Não consegui transcrever.");
        volatile char *p=result;
        for(size_t i=0;i<sizeof result;i++)p[i]=0;
        atomic_store(&stt_busy,false);
    }
}
void app_main(void) {
    puts("PATO WAKE START");
    srmodel_list_t *models=srmodel_load(model_bin_start);
    char *name=models?esp_srmodel_filter(models,ESP_WN_PREFIX,"pt_olaesp"):NULL;
    if(!name){puts("PATO WAKE ERROR MODEL_MISSING");return;}
    afe_config_t *cfg=afe_config_init("M",models,AFE_TYPE_SR,AFE_MODE_LOW_COST);
    if(!cfg){puts("PATO WAKE ERROR MODEL_CONFIG");return;}
    cfg->aec_init=false;
    cfg->se_init=false;
    cfg->ns_init=false;
    cfg->vad_init=true;
    cfg->vad_model_name=NULL; // WebRTC VAD: no second model image.
    cfg->vad_mode=VAD_MODE_2;
    cfg->vad_min_speech_ms=96;
    cfg->vad_min_noise_ms=160;
    cfg->wakenet_init=true;
    cfg->wakenet_model_name=name;
    cfg->wakenet_mode=DET_MODE_95;
    cfg->agc_init=true;
    afe=esp_afe_handle_from_config(cfg);
    afe_state=afe?afe->create_from_config(cfg):NULL;
    afe_config_free(cfg);
    if(!afe_state){puts("PATO WAKE ERROR MODEL_INIT");return;}
    int n=afe->get_feed_chunksize(afe_state);
    int channels=afe->get_feed_channel_num(afe_state);
    if(n<1 || n>1024 || channels!=1){puts("PATO WAKE ERROR CHUNK");return;}
    int16_t *pcm=calloc(n,sizeof *pcm),*raw=calloc(3*n,sizeof *raw);
    if(!pcm || !raw){puts("PATO WAKE ERROR ALLOC"); free(pcm); free(raw); return;}
    if(audio_start()!=ESP_OK){free(pcm);free(raw);return;}
    vTaskDelay(pdMS_TO_TICKS(180));
    if(lcd_start()!=ESP_OK || lcd_color(0x0000)!=ESP_OK){
        puts("PATO WAKE ERROR LCD");return;
    }
    if(xTaskCreatePinnedToCore(touch_task,"pato_touch",3072,NULL,2,NULL,1)!=pdPASS)
        puts("PATO TOUCH ERROR TASK");
    text_queue=xQueueCreate(1,PATO_SCREEN_TEXT_CAP);
    if(!text_queue){puts("PATO WAKE ERROR TEXT_QUEUE");return;}
    if(xTaskCreatePinnedToCore(eyes_task,"pato_eyes",6144,NULL,3,NULL,1)!=pdPASS){
        puts("PATO WAKE ERROR EYES_TASK");return;
    }
    puts("PATO EYES ANIMATION STARTED");
    listener=xTaskGetCurrentTaskHandle();
    int threshold=afe->set_wakenet_threshold(afe_state,1,0.56f);
    if(xTaskCreate(inspect_audio,"pato_afe_fetch",6144,NULL,6,NULL)!=pdPASS){
        puts("PATO WAKE ERROR AFE_TASK");return;
    }
    printf("PATO WAKE READY %s %d afe threshold_status=%d\n",name,n,threshold);
    fflush(stdout);
    int64_t last_levels=0, wake_allowed_after=esp_timer_get_time()+500000;
    int peak=0, count=0;
    struct listen_state listen={0};
    static pato_record_t record;
    int16_t *utterance=heap_caps_malloc(PATO_STT_MAX*sizeof(*utterance),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!utterance)puts("PATO STT CAPTURE UNAVAILABLE");
    if(xTaskCreate(stt_worker,"pato_stt",9216,&record,3,&stt_task_handle)!=pdPASS)
        puts("PATO STT ERROR TASK");
    while(1){
        size_t got=0;
        if(i2s_channel_read(rx,raw,3*n*sizeof *raw,&got,700)!=ESP_OK ||
           got!=3*n*sizeof *raw){
            puts("PATO WAKE ERROR READ");
            vTaskDelay(pdMS_TO_TICKS(250));
            continue;
        }
        int64_t now=esp_timer_get_time();
        for(int i=0;i<n;i++){
            pcm[i]=reduce(raw+3*i);
            int v=abs((int)pcm[i]);
            if(v>peak)peak=v;
        }
        if(listen.active)pato_record_push(&record,pcm,(size_t)n);
        afe->feed(afe_state,pcm);
        const bool heard=ulTaskNotifyTake(pdTRUE,0)>0;
        const uint32_t ms=(uint32_t)(now/1000);
        const enum listen_event e=listen_step(&listen,ms,heard && now>=wake_allowed_after && !atomic_load(&stt_busy),
                                             atomic_load(&latest_vad));
        if(e==LISTEN_WAKE){
            pato_record_begin(&record,utterance,PATO_STT_MAX);
            printf("PATO WAKE DETECTED %d\n",++count);
            atomic_store(&eyes_listening,true);
            puts("PATO WAKE LISTEN START");
            fflush(stdout);
        }else if(e==LISTEN_SPEECH){
            record.speech=true;
            printf("PATO WAKE SPEECH START %u\n",(unsigned)(ms-listen.opened_ms));
            fflush(stdout);
        }else if(e>=LISTEN_END_PAUSE){
            const size_t samples=pato_record_end(&record);
            printf("PATO STT CAPTURE %u samples\n",(unsigned)samples);
            if(samples && stt_task_handle && atomic_load(&stt_connected)){
                atomic_store(&stt_busy,true);
                text_publish("Transcrevendo...");
                xTaskNotifyGive(stt_task_handle);
            } else {
                if(samples)text_publish("Wi-Fi não configurado.");
                pato_record_wipe(&record);
            }
            const char *reason=e==LISTEN_END_PAUSE?"pause":e==LISTEN_END_NO_SPEECH?"no_speech":"limit";
            printf("PATO WAKE LISTEN END %s %u\n",reason,(unsigned)(ms-listen.opened_ms));
            atomic_store(&eyes_listening,false);
            wake_allowed_after=esp_timer_get_time()+400000;
            fflush(stdout);
        }
        if(now-last_levels>=3000000){
            printf("PATO WAKE PEAK %d\n",peak);
            fflush(stdout);
            last_levels=now;
            peak=0;
        }
    }
}
