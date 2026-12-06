#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t base_q8;
    uint32_t sum;
    unsigned samples, press_count, near_count, failures;
    bool pressed, near;
} pato_touch_t;

static inline void pato_touch_sample(pato_touch_t *s, uint32_t value, bool calibrating) {
    if (!value) {
        s->press_count=s->near_count=0;
        if (++s->failures>=15) { s->failures=15; s->pressed=s->near=false; }
        return;
    }
    s->failures=0;
    if (calibrating) {
        if (value>=2050 && value<=2510) {
            s->sum+=value;
            s->base_q8=(int32_t)(s->sum*256/++s->samples);
        }
        return;
    }
    const int32_t delta=(int32_t)value-s->base_q8/256;
    if (!s->pressed && !s->near && delta<36 && delta>-400)
        s->base_q8+=((int32_t)value*256-s->base_q8)/112;
    const bool near_change=s->near?delta<=36:delta>=60;
    const bool press_change=s->pressed?delta<=115:delta>=185;
    s->near_count=near_change?s->near_count+1:0;
    s->press_count=press_change?s->press_count+1:0;
    if (s->near_count>=3) { s->near=!s->near; s->near_count=0; }
    if (s->press_count>=3) { s->pressed=!s->pressed; s->press_count=0; }
}
static inline int pato_compose_lids(int blink_open, int touch_open) {
    return blink_open<touch_open?blink_open:touch_open;
}
