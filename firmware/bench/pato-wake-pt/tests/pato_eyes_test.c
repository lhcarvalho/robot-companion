#include <assert.h>
#include "pato_eyes.h"
int main(void) {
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
