#ifndef PATO_VOICE_ORDER_H
#define PATO_VOICE_ORDER_H
#include <stdint.h>
enum {
    PATO_VOICE_CONVERSATION=0,
    PATO_VOICE_KOKORO=4,
    PATO_VOICE_GEMINI=5,
    PATO_VOICE_FISH=6,
    PATO_VOICE_HEYGEN=7,
    PATO_VOICE_LIVE_FLAG=0x100,
    PATO_VOICE_PIPE_FLAG=0x200,
};
typedef int (*pato_voice_attempt)(const char *,int64_t,unsigned);
/* Return 0 only when all routes failed before playing; caller uses local
   eSpeak in that case. Never restart into another voice after audible output. */
static inline int pato_preferred_cloud_speak(const char *text,int64_t start,
                                             pato_voice_attempt attempt) {
    static const unsigned order[]={PATO_VOICE_FISH,PATO_VOICE_HEYGEN,
                                   PATO_VOICE_KOKORO,PATO_VOICE_GEMINI};
    for(unsigned i=0;i<sizeof order/sizeof *order;i++) {
        const int r=attempt(text,start,order[i]|PATO_VOICE_LIVE_FLAG);
        if(r!=0)return r;
    }
    return 0;
}
#endif
