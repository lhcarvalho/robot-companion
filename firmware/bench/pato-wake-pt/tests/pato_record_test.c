#include <assert.h>
#include "pato_record.h"
int main(void) {
    pato_record_t s={0};
    int16_t ram[5]={0}, pcm[]={1,-2,3};
    pato_record_push(&s,pcm,3);
    assert(s.count==0);
    pato_record_begin(&s,ram,5);
    pato_record_push(&s,pcm,3);
    assert(pato_record_end(&s)==0);
    pato_record_wipe(&s);
    assert(!ram[0] && !ram[1] && !ram[2]);
    pato_record_begin(&s,ram,5);
    pato_record_push(&s,pcm,3);
    s.speech=true;
    pato_record_push(&s,pcm,3);
    assert(ram[0]==1 && ram[1]==-2 && ram[4]==-2 && pato_record_end(&s)==5);
    uint8_t h[44];pato_wav_header(h,16000);
    assert(!memcmp(h,"RIFF",4) && !memcmp(h+8,"WAVEfmt ",8));
    assert(h[20]==1 && h[22]==1 && h[24]==0x80 && h[25]==0x3e && h[34]==16);
    assert(!memcmp(h+36,"data",4) && h[40]==0 && h[41]==0x7d);
    pato_record_wipe(&s);
    assert(!ram[4] && !s.speech);
}
