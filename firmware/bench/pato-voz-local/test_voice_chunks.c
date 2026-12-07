#include "pato_voice_chunks.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
    const char *s="Sem sensor, ele para. Depois pode pedir ajuda!";
    size_t n=pato_voice_chunk(s,strlen(s));
    assert(n==strlen("Sem sensor, ele para."));
    assert(pato_voice_chunk(s+n+1,strlen(s)-n-1)==strlen("Depois pode pedir ajuda!"));
    const char *abbr="Pergunte ao Dr. Silva. Depois volte.";
    assert(pato_voice_chunk(abbr,strlen(abbr))==strlen("Pergunte ao Dr. Silva."));
    const char *dec="O valor é 12.5 volts. Aguarde.";
    assert(pato_voice_chunk(dec,strlen(dec))==strlen("O valor é 12.5 volts."));
    char longtext[400];
    memset(longtext,'a',sizeof longtext-1);longtext[sizeof longtext-1]=0;
    longtext[147]=(char)0xC3;longtext[148]=(char)0xA1;
    assert(pato_voice_chunk(longtext,strlen(longtext))==147);
    longtext[121]=',';longtext[122]=' ';
    assert(pato_voice_chunk(longtext,strlen(longtext))==122);
    assert(pato_pcm_complete(7200,1200000,true));
    assert(!pato_pcm_complete(7200,1200000,false));
    assert(!pato_pcm_complete(7201,1200000,true));
    assert(!pato_pcm_complete(1200002,1200000,true));
    assert(!pato_pcm_complete(0,1200000,true));
    puts("Divisão de frases, UTF-8 e proteção contra PCM truncado: OK");
}
