#ifndef PATO_DRAWING_H
#define PATO_DRAWING_H
#include <stdbool.h>
#include <stdint.h>
enum { PATO_DRAW_ACTION=207, PATO_DRAW_LIMIT=28, PATO_DRAW_POINTS=16,
       PATO_DRAW_WIDTH=320, PATO_DRAW_HEIGHT=240 };
typedef struct { uint8_t x,y; } pato_point;
typedef enum { DRAW_CIRCLE,DRAW_LINE,DRAW_RECT,DRAW_POLY } pato_form_type;
typedef struct {
    uint16_t color;
    uint8_t type,n,size;
    pato_point p[PATO_DRAW_POINTS];
} pato_form;
typedef struct {
    uint16_t background;
    uint8_t seconds,n;
    pato_form form[PATO_DRAW_LIMIT];
} pato_scene;
bool pato_drawing_parse(const char *json,pato_scene *scene);
void pato_drawing_raster(const pato_scene *scene,uint16_t *pixels);
bool pato_drawing_publish(const pato_scene *scene);
#endif
