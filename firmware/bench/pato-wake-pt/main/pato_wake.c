/*
 * SPDX-License-Identifier: Apache-2.0
 * ES8311 register values: Waveshare ESP32-P4-NANO-WIFI6-DB
 * examples/Arduino/i2s/ES8311.cpp, originally following Espressif esp_codec_dev.
 * No input audio is saved or transmitted.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "esp_afe_sr_models.h"
#include "esp_wn_iface.h"
#include "esp_wn_models.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "model_path.h"

#define AMP_GPIO GPIO_NUM_53
#define PCM_RATE 48000
#define N_TAPS 25

extern const uint8_t model_bin_start[] asm("_binary_srmodels_bin_start");
static i2s_chan_handle_t rx, tx;
static int16_t chirp[480];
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

static void beep(void) {
    size_t sent;
    gpio_set_level(AMP_GPIO,1);
    for (int block=0;block<12;block++){
        int amp=(block==0 || block==11)?400:950;
        for(size_t i=0;i<sizeof chirp/sizeof chirp[0];i++)
            chirp[i]=((i%48)<24)?amp:-amp;
        if(i2s_channel_write(tx,chirp,sizeof chirp,&sent,200)!=ESP_OK) break;
    }
    vTaskDelay(pdMS_TO_TICKS(45));
    gpio_set_level(AMP_GPIO,0);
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
static void inspect_audio(void *arg) {
    for (;;) {
        afe_fetch_result_t *r=afe->fetch(afe_state);
        if(r && r->ret_value==ESP_OK && r->wakeup_state==WAKENET_DETECTED)
            xTaskNotifyGive(listener);
        if(!r || r->ret_value!=ESP_OK) vTaskDelay(pdMS_TO_TICKS(10));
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
    cfg->vad_init=false;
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
    puts("PATO WAKE SPEAKER SELFTEST");
    beep();
    vTaskDelay(pdMS_TO_TICKS(180));
    beep();
    listener=xTaskGetCurrentTaskHandle();
    int threshold=afe->set_wakenet_threshold(afe_state,1,0.56f);
    if(xTaskCreate(inspect_audio,"pato_afe_fetch",6144,NULL,6,NULL)!=pdPASS){
        puts("PATO WAKE ERROR AFE_TASK");return;
    }
    printf("PATO WAKE READY %s %d afe threshold_status=%d\n",name,n,threshold);
    fflush(stdout);
    int64_t last_levels=0, ignore_until=esp_timer_get_time()+500000;
    int peak=0, count=0;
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
        if(now>=ignore_until) afe->feed(afe_state,pcm);
        uint32_t heard=ulTaskNotifyTake(pdTRUE,0);
        if(now>=ignore_until && heard){
            printf("PATO WAKE DETECTED %d\n",++count);
            fflush(stdout);
            beep();
            ignore_until=esp_timer_get_time()+900000;
        }
        if(now-last_levels>=3000000){
            printf("PATO WAKE PEAK %d\n",peak);
            fflush(stdout);
            last_levels=now;
            peak=0;
        }
    }
}
