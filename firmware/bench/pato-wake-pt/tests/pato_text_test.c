#include <assert.h>
#include "pato_text.h"
int main(void) {
    assert(pato_text_wire_x(0,252)==251 && pato_text_wire_x(251,252)==0);
    assert(pato_text_wire_x(10,252)==241 && pato_text_wire_x(11,252)==240);
    const char *s="Olá, Pato!\nVocê entendeu?\nAçúcar.";
    pato_text_page_t p=pato_text_page(s,0);
    assert(p.cells[0][2]==0xe1 && p.cells[1][3]==0xea);
    assert(p.cells[2][1]==0xe7 && !p.next);
    s="Uma frase comprida demais, continua em outra linha e pode passar para a próxima página.";
    p=pato_text_page(s,0);
    assert(p.cells[0][0]=='U' && p.cells[1][0]=='d' && p.next>0);
    size_t cursor=p.next;
    p=pato_text_page(s,cursor);
    assert(p.cells[0][0]);
    const char *u="Pato 🦆 ouviu";
    size_t i=5;
    assert(pato_text_next(u,&i)=='?' && pato_text_next(u,&i)==' ');
}
