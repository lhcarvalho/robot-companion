#pragma once
#include <stdint.h>
#include <stddef.h>

enum { PATO_TEXT_COLS=21, PATO_TEXT_ROWS=3 };
#define PATO_TEXT_CAP 768
typedef struct {
    uint16_t cells[PATO_TEXT_ROWS][PATO_TEXT_COLS];
    size_t next;
} pato_text_page_t;

/* Most pt-BR diacritics use two-byte UTF-8; display unsupported code points
   as one fallback glyph without splitting subsequent text. */
static inline uint16_t pato_text_next(const char *s,size_t *i) {
    const uint8_t c=(uint8_t)s[*i];
    if(!c)return 0;
    ++*i;
    if(c<128)return c;
    const uint8_t n=(uint8_t)s[*i];
    if(c==0xc3 && (n&0xc0)==0x80){++*i;return 0xc0+(n&63);}
    while(((uint8_t)s[*i]&0xc0)==0x80)++*i;
    return '?';
}
static inline pato_text_page_t pato_text_page(const char *s,size_t from) {
    pato_text_page_t p={0};
    size_t i=from;
    for(unsigned row=0;row<PATO_TEXT_ROWS && s[i];row++){
        while(s[i]==' ' || s[i]=='\r' || s[i]=='\t')++i;
        unsigned col=0;
        size_t last_space=0;
        unsigned last_col=0;
        while(s[i] && col<PATO_TEXT_COLS){
            const uint16_t k=pato_text_next(s,&i);
            if(k=='\n')break;
            const uint16_t g=(k=='\r' || k=='\t')?' ':k;
            if(g==' '){last_space=i;last_col=col;}
            p.cells[row][col++]=g;
        }
        if(col==PATO_TEXT_COLS && s[i] && s[i]!=' ' && s[i]!='\n' && last_space){
            i=last_space;
            for(unsigned j=last_col;j<PATO_TEXT_COLS;j++)p.cells[row][j]=0;
        }
        if(col==PATO_TEXT_COLS && s[i]=='\n')++i;
    }
    while(s[i]==' ' || s[i]=='\r' || s[i]=='\t' || s[i]=='\n')++i;
    p.next=s[i]?i:0;
    return p;
}

/* The back of the landscape panel consumes each visible row right to left. */
static inline unsigned pato_text_wire_x(unsigned x,unsigned width) {
    return width-1-x;
}
