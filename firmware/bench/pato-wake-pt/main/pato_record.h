#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdbool.h>

enum { PATO_STT_RATE=16000, PATO_STT_MAX=PATO_STT_RATE*15, PATO_WAV_HEADER=44 };
typedef struct {
    int16_t *pcm;
    size_t count,capacity;
    bool active,speech;
} pato_record_t;

static inline void pato_record_begin(pato_record_t *r, int16_t *buf, size_t capacity) {
    *r=(pato_record_t){.pcm=buf,.capacity=capacity,.active=buf!=NULL};
}
static inline void pato_record_push(pato_record_t *r,const int16_t *pcm,size_t n) {
    if(!r->active)return;
    if(n>r->capacity-r->count)n=r->capacity-r->count;
    if(n){memcpy(r->pcm+r->count,pcm,n*sizeof(*pcm));r->count+=n;}
}
static inline size_t pato_record_end(pato_record_t *r) {
    r->active=false;
    return r->speech?r->count:0;
}
static inline void pato_record_wipe(pato_record_t *r) {
    if(r->pcm && r->count) {
        volatile int16_t *samples=r->pcm;
        for(size_t i=0;i<r->count;i++) samples[i]=0;
    }
    r->count=0;
    r->speech=false;
    r->active=false;
}
static inline void pato_wav_u32(uint8_t *dst,uint32_t value) {
    for(unsigned i=0;i<4;i++)dst[i]=(uint8_t)(value>>(i*8));
}
static inline void pato_wav_header(uint8_t h[PATO_WAV_HEADER],size_t samples) {
    const uint32_t bytes=(uint32_t)(samples*2);
    memset(h,0,PATO_WAV_HEADER);
    memcpy(h,"RIFF",4);pato_wav_u32(h+4,36+bytes);
    memcpy(h+8,"WAVEfmt ",8);pato_wav_u32(h+16,16);
    h[20]=1;h[22]=1;pato_wav_u32(h+24,PATO_STT_RATE);pato_wav_u32(h+28,2*PATO_STT_RATE);
    h[32]=2;h[34]=16;memcpy(h+36,"data",4);pato_wav_u32(h+40,bytes);
}
