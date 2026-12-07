/*
 * Bench overlay for the retained ESP32-P4 wake/display object.
 * Only its xQueueReceive relocation is redirected here, so the eyes task
 * remains the sole writer to the panel. No direct SPI access on the LLM task.
 */
#include "pato_drawing.h"
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

extern esp_err_t lcd_window(int,int,int,int);
extern esp_err_t lcd_bytes(bool,const uint8_t *,size_t);
extern esp_err_t lcd_color(uint16_t);
extern esp_err_t eyes_status(bool);
extern atomic_bool eyes_listening;
extern uint8_t last_eye[0x7500]; // Verified against the retained wake .obj in build.py.
extern QueueHandle_t text_queue;

static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
static pato_scene mailbox;
static bool queued;
static uint16_t *frame;
static uint8_t row[2*PATO_DRAW_WIDTH] __attribute__((aligned(4)));

bool pato_drawing_publish(const pato_scene *s){
    if(!s||!s->n)return false;
    portENTER_CRITICAL(&mux);
    mailbox=*s;
    queued=true;
    portEXIT_CRITICAL(&mux);
    return true;
}
static bool take(pato_scene *s){
    portENTER_CRITICAL(&mux);
    const bool ready=queued;
    if(ready){*s=mailbox;queued=false;}
    portEXIT_CRITICAL(&mux);
    return ready;
}
static esp_err_t flush(void){
    enum { W=PATO_DRAW_WIDTH,H=PATO_DRAW_HEIGHT };
    for(int y=0;y<H;++y){
        for(int x=0;x<W;++x){
            const uint16_t c=frame[y*W+W-1-x]; // Same right-to-left wire order as on-screen text.
            row[2*x]=c>>8;row[2*x+1]=c;
        }
        // Native ST7789 addresses are transposed for the landscape view.
        // Separate half-rows keep every transaction below the existing DMA limit.
        esp_err_t e=lcd_window(y,0,y,W/2-1);
        if(e==ESP_OK)e=lcd_bytes(true,row,W);
        if(e==ESP_OK)e=lcd_window(y,W/2,y,W-1);
        if(e==ESP_OK)e=lcd_bytes(true,row+W,W);
        if(e!=ESP_OK)return e;
    }
    return ESP_OK;
}
BaseType_t pato_drawing_screen_receive(QueueHandle_t q,void *item,TickType_t wait){
    pato_scene s;
    if(q==text_queue&&take(&s)){
        if(!frame)frame=heap_caps_malloc(PATO_DRAW_WIDTH*PATO_DRAW_HEIGHT*sizeof(*frame),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(frame){
            do {
                pato_drawing_raster(&s,frame);
                if(flush()!=ESP_OK){puts("PATO DRAW PANEL ERROR");break;}
                printf("PATO DRAW DISPLAY seconds=%u shapes=%u\n",(unsigned)s.seconds,(unsigned)s.n);
                const int64_t deadline=esp_timer_get_time()+(int64_t)s.seconds*1000000;
                bool replaced=false;
                while(esp_timer_get_time()<deadline){
                    if(take(&s)){replaced=true;break;}
                    vTaskDelay(pdMS_TO_TICKS(10)>0?pdMS_TO_TICKS(10):1);
                }
                if(!replaced)break;
            }while(true);
            if(lcd_color(0)==ESP_OK){
                memset(last_eye,0,sizeof last_eye); // panel and eye cache are both black again
                if(eyes_status(atomic_load(&eyes_listening))==ESP_OK)puts("PATO DRAW RESTORE EYES");
                else puts("PATO DRAW RESTORE STATUS ERROR");
            }else{
                memset(last_eye,0xFF,sizeof last_eye);
                puts("PATO DRAW CLEAR ERROR");
            }
        }else puts("PATO DRAW ALLOC ERROR");
    }
    return xQueueReceive(q,item,wait);
}
