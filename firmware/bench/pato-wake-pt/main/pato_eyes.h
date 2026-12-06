#pragma once
#include <stdbool.h>
#include <stdint.h>

#define PATO_EYE_W 72
#define PATO_EYE_H 104

static inline uint16_t eye_rgb(unsigned r,unsigned g,unsigned b) {
    return (uint16_t)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));
}
static inline bool eye_ellipse(int x,int y,int rx,int ry) {
    return x*x*ry*ry+y*y*rx*rx<=rx*rx*ry*ry;
}
static inline uint16_t pato_eye_pixel(int x,int y,int listening,int open,int gaze_x,int gaze_y) {
    if (open<18) {
        if(y>=-1 && y<=1 && x>=-26 && x<=26)
            return eye_rgb(93,202,207);
        return 0;
    }
    const int sy=(y*256)/open;
    if (!eye_ellipse(x,sy,34,49))
        return 0;
    int lid=-31-(listening*19)/256 + 6*(1156-x*x)/1156;
    if (sy<lid)
        return 0;
    const int px=x-gaze_x;
    const int py=sy-(((256-listening)*10)/256+gaze_y);
    if (eye_ellipse(px,py,17,24)) {
        if(eye_ellipse(px+6,py+8,4,5)) return eye_rgb(225,255,253);
        if(eye_ellipse(px-5,py-7,2,3)) return eye_rgb(140,225,222);
        return eye_rgb(11,82,91);
    }
    const int top=(49-sy)/6;
    return eye_rgb(102+top,209+top,217+top);
}
