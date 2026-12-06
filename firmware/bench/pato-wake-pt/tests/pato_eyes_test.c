#include <assert.h>
#include "pato_eyes.h"
#include "pato_touch.h"
static void test_touch(void) {
    pato_touch_t s={.base_q8=2300*256};
    for (int i=0;i<15;i++) pato_touch_sample(&s,2340,true);
    assert(s.base_q8/256==2340 && !s.pressed);
    for (int i=0;i<3;i++) pato_touch_sample(&s,2420,false);
    assert(s.near && !s.pressed);
    for (int i=0;i<3;i++) pato_touch_sample(&s,2550,false);
    assert(s.near && s.pressed);
    for (int i=0;i<50;i++) pato_touch_sample(&s,2470,false);
    assert(s.pressed && pato_compose_lids(256,0)==0);
    for (int i=0;i<3;i++) pato_touch_sample(&s,2340,false);
    assert(!s.pressed && !s.near);
    assert(pato_compose_lids(256,256)==256 && pato_compose_lids(0,256)==0);
    for (int i=0;i<3;i++) pato_touch_sample(&s,2550,false);
    for (int i=0;i<15;i++) pato_touch_sample(&s,0,false);
    assert(!s.pressed && !s.near);
}
int main(void) {
    test_touch();
    assert(pato_eye_pixel(0,-40,0,256,0,0)==0);
    assert(pato_eye_pixel(0,-40,256,256,0,0)!=0);
    assert(pato_eye_pixel(0,31,0,256,0,0)==eye_rgb(11,82,91));
    assert(pato_eye_pixel(0,31,256,256,0,0)!=eye_rgb(11,82,91));
    assert(pato_eye_pixel(0,0,0,0,0,0)!=0);
    assert(pato_eye_pixel(0,20,0,0,0,0)==0);
    assert(pato_eye_pixel(-6,-8,256,256,0,0)==eye_rgb(225,255,253));
    assert(pato_eye_pixel(-5,-8,256,256,3,0)==eye_rgb(225,255,253));
    assert(pato_eye_pixel(-10,-8,256,256,3,0)!=eye_rgb(225,255,253));
}
