
#include <stdbool.h>
#include <stdint.h>
#include <assert.h>
#include <stddef.h>
enum {BLOCK=512};
static int16_t output[50000];
static size_t nout;
static bool write_frames(const int16_t *p,size_t n){for(size_t i=0;i<n;i++)output[nout++]=p[i];return true;}
typedef struct {
    int16_t up[BLOCK+2];
    int16_t last;
    unsigned lo,rate,phase;
    bool have_lo;
    bool have_last;
} pm_state;
static bool push_pcm(pm_state *s,const uint8_t *data,size_t n) {
    size_t used=0;
    for(size_t i=0;i<n;i++){
        if(!s->have_lo){s->lo=data[i];s->have_lo=true;continue;}
        int32_t sample=(int16_t)(s->lo|((unsigned)data[i]<<8));
        // Attenuate to leave headroom on the same speaker.
        sample=sample*4/5;
        if(s->rate==44100){
            if(s->have_last){
                while(s->phase<48000){
                    const int32_t v=s->last+(int32_t)(((int64_t)sample-s->last)*s->phase/48000);
                    s->up[used++]=(int16_t)v;
                    s->phase+=44100;
                }
                s->phase-=48000;
            }
        }else{
            s->up[used++]=(int16_t)(s->have_last?((int32_t)s->last+sample)/2:sample);
            s->up[used++]=(int16_t)sample;
        }
        s->last=(int16_t)sample;
        s->have_last=true;
        s->have_lo=false;
    }
    return !used||write_frames(s->up,used);
}

int main(void){
 pm_state s={0};
 const uint8_t x[]={0,0x80,0,0,0xff,0x7f};
 assert(push_pcm(&s,x,1)&&s.have_lo&&nout==0);
 assert(push_pcm(&s,x+1,4)&&s.have_lo&&nout==4);
 assert(push_pcm(&s,x+5,1)&&!s.have_lo&&nout==6);
 assert(output[0]==-26214&&output[1]==-26214&&output[2]==-13107&&output[3]==0&&output[4]==13106&&output[5]==26213);

 pm_state t={.rate=44100};
 nout=0;
 const uint8_t solo[]={0x10,0x27};
 for(unsigned i=0;i<44101;i++) assert(push_pcm(&t,solo,2));
 assert(nout==48000);
 for(unsigned i=0;i<nout;i++) assert(output[i]==8000);
}
