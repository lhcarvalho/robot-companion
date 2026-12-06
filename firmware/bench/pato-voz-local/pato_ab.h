#ifndef PATO_AB_H
#define PATO_AB_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { PATO_SET_VOICE_LOCAL=8, PATO_SET_VOICE_AUTO=9 };

static inline unsigned pato_test_mode(const char *text)
{
    if (!text) return false;
    char normalized[40];
    size_t n=0;
    bool blank=false;
    for (const unsigned char *p=(const unsigned char *)text; *p; ++p) {
        unsigned char c=*p;
        if (c>='A'&&c<='Z') c=(unsigned char)(c+'a'-'A');
        if (c==' '||c=='\t'||c=='\r'||c=='\n'||c=='.'||c=='!'||c=='?'||c==',') {
            blank=n>0; continue;
        }
        if (((c<'a'||c>'z')&&c!='2')||n+blank>=sizeof(normalized)-1) return false;
        if(blank) normalized[n++]=' ';
        normalized[n++]=(char)c;
        blank=false;
    }
    normalized[n]=0;
    if (!strcmp(normalized,"usar voz local") || !strcmp(normalized,"usar a voz local"))
        return PATO_SET_VOICE_LOCAL;
    if (!strcmp(normalized,"usar voz online") || !strcmp(normalized,"usar a voz online"))
        return PATO_SET_VOICE_AUTO;
    if (!strcmp(normalized,"teste cinco") || !strcmp(normalized,"voz heygen")) return 7;
    if (!strcmp(normalized,"teste quatro") || !strcmp(normalized,"voz fish") || !strcmp(normalized,"teste fish") || !strcmp(normalized,"voz fich")) return 6;
    if (!strcmp(normalized,"voz gemini") || !strcmp(normalized,"teste gemini")) return 5;
    if (!strcmp(normalized,"voz local")) return 3;
    if (!strcmp(normalized,"voz online")) return 4;
    if (!strcmp(normalized,"teste dois") || !strcmp(normalized,"teste 2")) return 2;
    return !strcmp(normalized,"teste de voz") || !strcmp(normalized,"teste da voz");
}

static inline float pato_voice_level(const int16_t *s, size_t n)
{
    double power=0;
    size_t count=0;
    for(size_t i=0;i<n;i+=4) {
        float v=(float)s[i];
        if(v>512 || v < -512) { power+=(double)v*v; count++; }
    }
    return count?(float)(power/count):0.0f;
}

static inline void pato_scale_down(int16_t *s, size_t n, float gain)
{
    if (!(gain>0 && gain<1)) return;
    for(size_t i=0;i<n;i++) s[i]=(int16_t)(s[i]*gain);
}
#endif
