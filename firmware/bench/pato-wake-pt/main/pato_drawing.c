#include "pato_drawing.h"
#include "cJSON.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define RGB(r,g,b) (((r)>>3)<<11|((g)>>2)<<5|((b)>>3))
static const struct { const char *name; uint16_t rgb; } colors[]={
    {"branco",RGB(255,245,223)},{"preto",RGB(22,24,35)},{"azul",RGB(62,123,182)},
    {"azul_claro",RGB(167,221,255)},{"amarelo",RGB(255,214,68)},{"vermelho",RGB(237,63,87)},
    {"verde",RGB(49,150,88)},{"verde_claro",RGB(115,191,99)},{"marrom",RGB(139,85,64)},
    {"rosa",RGB(244,135,174)},{"cinza",RGB(129,144,158)},{"laranja",RGB(255,153,82)},
    {"roxo",RGB(136,86,172)}
};
static const cJSON *field(const cJSON *j,const char *s){return cJSON_GetObjectItemCaseSensitive(j,s);}
static bool keys(const cJSON *j,const char *const *allowed,unsigned count){
    if(!cJSON_IsObject(j))return false;
    unsigned seen=0;
    const cJSON *p;
    cJSON_ArrayForEach(p,j){
        unsigned k=0;
        while(k<count&&strcmp(allowed[k],p->string))++k;
        if(k==count||(seen&(1u<<k)))return false;
        seen|=1u<<k;
    }
    return seen==(1u<<count)-1;
}
#define KEYS(j,...) keys(j,(const char *const[]){__VA_ARGS__},sizeof((const char *[]){__VA_ARGS__})/sizeof(char *))
static bool number(const cJSON *v,unsigned lo,unsigned hi,uint8_t *out){
    if(!cJSON_IsNumber(v)||!(v->valuedouble>=lo&&v->valuedouble<=hi)||
       (double)v->valueint!=v->valuedouble)return false;
    *out=(uint8_t)v->valueint;
    return true;
}
static bool color(const cJSON *v,uint16_t *out){
    const char *s=cJSON_GetStringValue(v);
    if(!s)return false;
    for(unsigned i=0;i<sizeof colors/sizeof *colors;++i)
        if(!strcmp(s,colors[i].name)){*out=colors[i].rgb;return true;}
    return false;
}
static bool point(const cJSON *v,pato_point *p){
    return cJSON_IsArray(v)&&cJSON_GetArraySize(v)==2&&
        number(cJSON_GetArrayItem(v,0),0,100,&p->x)&&number(cJSON_GetArrayItem(v,1),0,100,&p->y);
}
static bool form(const cJSON *j,pato_form *f){
    const char *t=cJSON_GetStringValue(field(j,"tipo"));
    if(!t||!color(field(j,"cor"),&f->color))return false;
    if(!strcmp(t,"circulo")){
        f->type=DRAW_CIRCLE;
        return KEYS(j,"tipo","cor","x","y","raio")&&number(field(j,"x"),0,100,&f->p[0].x)&&
            number(field(j,"y"),0,100,&f->p[0].y)&&number(field(j,"raio"),1,50,&f->size);
    }
    if(!strcmp(t,"linha")||!strcmp(t,"retangulo")){
        const bool line=t[0]=='l';
        f->type=line?DRAW_LINE:DRAW_RECT;
        if(!(line?KEYS(j,"tipo","cor","de","ate","espessura"):KEYS(j,"tipo","cor","de","ate")))return false;
        return point(field(j,"de"),&f->p[0])&&point(field(j,"ate"),&f->p[1])&&
               (!line||number(field(j,"espessura"),1,8,&f->size));
    }
    if(strcmp(t,"poligono")||!KEYS(j,"tipo","cor","pontos"))return false;
    const cJSON *p=field(j,"pontos"),*v;
    const int n=cJSON_GetArraySize(p);
    if(!cJSON_IsArray(p)||n<3||n>PATO_DRAW_POINTS)return false;
    f->type=DRAW_POLY;
    cJSON_ArrayForEach(v,p)if(!point(v,&f->p[f->n++]))return false;
    return true;
}
static bool bounded_json(const char *s){
    unsigned depth=0;
    bool quoted=false,escaped=false;
    if(!s)return false;
    for(size_t i=0;s[i];++i){
        if(i>=8191)return false;
        char c=s[i];
        if(quoted){
            if(escaped){ if(c=='u'&&!strncmp(s+i,"u0000",5))return false; escaped=false; }
            else if(c=='\\')escaped=true;
            else if(c=='"')quoted=false;
        }else if(c=='"')quoted=true;
        else if(c=='['||c=='{'){if(++depth>6)return false;}
        else if(c==']'||c=='}'){if(!depth)return false;--depth;}
    }
    return !depth&&!quoted;
}
bool pato_drawing_parse(const char *json,pato_scene *out){
    if(!out||!bounded_json(json))return false;
    cJSON *j=cJSON_ParseWithOpts(json,NULL,true);
    const cJSON *forms=field(j,"formas"),*f;
    const int n=cJSON_GetArraySize(forms);
    memset(out,0,sizeof *out);
    bool ok=KEYS(j,"duracao_s","fundo","formas")&&number(field(j,"duracao_s"),1,10,&out->seconds)&&
        color(field(j,"fundo"),&out->background)&&cJSON_IsArray(forms)&&n>=1&&n<=PATO_DRAW_LIMIT;
    if(ok)cJSON_ArrayForEach(f,forms){
        if(!form(f,&out->form[out->n++])){ok=false;break;}
    }
    cJSON_Delete(j);
    return ok;
}

enum { W=PATO_DRAW_WIDTH,H=PATO_DRAW_HEIGHT, LEFT=(W-H)/2 };
static int unit(int n){return (n*(H-1)+50)/100;}
static void span(uint16_t *p,int y,int x,int end,uint16_t color){
    if(y<0||y>=H)return;
    if(x<LEFT)x=LEFT;
    if(end>=LEFT+H)end=LEFT+H-1;
    for(;x<=end;++x)p[y*W+x]=color;
}
static void disk(uint16_t *p,int x,int y,int r,uint16_t color){
    int extent=r;
    for(int dy=0;dy<=r;++dy){
        while(extent*extent+dy*dy>r*r)--extent;
        span(p,y+dy,x-extent,x+extent,color);
        if(dy)span(p,y-dy,x-extent,x+extent,color);
    }
}
static void line(uint16_t *p,int x,int y,int X,int Y,int r,uint16_t c){
    int dx=abs(X-x), dy=-abs(Y-y), err=dx+dy,sx=(x<X)?1:-1,sy=(y<Y)?1:-1;
    for(;;){
        disk(p,x,y,r,c);
        if(x==X&&y==Y)break;
        int e=2*err;
        if(e>=dy){err+=dy;x+=sx;}
        if(e<=dx){err+=dx;y+=sy;}
    }
}
static void poly(uint16_t *p,const pato_form *f){
    int x[PATO_DRAW_POINTS],y[PATO_DRAW_POINTS],min=H,max=0;
    for(unsigned i=0;i<f->n;++i){
        x[i]=LEFT+unit(f->p[i].x);y[i]=unit(f->p[i].y);
        if(y[i]<min)min=y[i];
        if(y[i]>max)max=y[i];
    }
    for(int row=min;row<max;++row){
        int hit[PATO_DRAW_POINTS],n=0;
        for(unsigned i=0,j=f->n-1;i<f->n;j=i++){
            if((y[i]>row)==(y[j]>row))continue;
            int pos=x[i]+(row-y[i])*(x[j]-x[i])/(y[j]-y[i]);
            int k=n++;
            while(k&&hit[k-1]>pos){hit[k]=hit[k-1];--k;}
            hit[k]=pos;
        }
        for(int i=1;i<n;i+=2)span(p,row,hit[i-1],hit[i],f->color);
    }
    for(unsigned i=0,j=f->n-1;i<f->n;j=i++)line(p,x[i],y[i],x[j],y[j],0,f->color);
}
void pato_drawing_raster(const pato_scene *s,uint16_t *p){
    for(unsigned i=0;i<W*H;++i)p[i]=s->background;
    for(unsigned i=0;i<s->n;++i){
        const pato_form *f=&s->form[i];
        const int x=LEFT+unit(f->p[0].x),y=unit(f->p[0].y),X=LEFT+unit(f->p[1].x),Y=unit(f->p[1].y);
        switch(f->type){
            case DRAW_CIRCLE:disk(p,x,y,unit(f->size),f->color);break;
            case DRAW_LINE:{int r=unit(f->size)/2;line(p,x,y,X,Y,r,f->color);break;}
            case DRAW_RECT:
                for(int row=y<Y?y:Y;row<=(y>Y?y:Y);++row)span(p,row,x<X?x:X,x>X?x:X,f->color);
                break;
            case DRAW_POLY:poly(p,f);break;
        }
    }
}
