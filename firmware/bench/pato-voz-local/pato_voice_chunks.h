#ifndef PATO_VOICE_CHUNKS_H
#define PATO_VOICE_CHUNKS_H
#include <stdbool.h>
#include <stddef.h>
static inline bool pato_voice_space(unsigned char c){
    return c==' '||c=='\r'||c=='\n'||c=='\t';
}
/* Byte limit, with preference for a natural break and no split inside UTF-8. */
enum { PATO_SENTENCE_BYTES=148 };
static inline size_t pato_voice_chunk(const char *s,size_t n){
    if(!n)return 0;
    const size_t end=n<PATO_SENTENCE_BYTES?n:PATO_SENTENCE_BYTES;
    size_t last_space=0,last_pause=0;
    for(size_t i=0;i<end;i++){
        if(i&&pato_voice_space((unsigned char)s[i]))last_space=i;
        if((s[i]=='.'||s[i]=='?'||s[i]=='!')&&(i+1==n||pato_voice_space((unsigned char)s[i+1]))){
            // Do not split common short abbreviations such as Sr. or Dr.
            size_t word=i;
            while(word&&!pato_voice_space((unsigned char)s[word-1]))--word;
            if(s[i]!='.'||i+1==n||i-word>3)return i+1;
        }
        if(i>=45&&(s[i]==';'||s[i]==','||s[i]==':')&&(i+1==n||pato_voice_space((unsigned char)s[i+1])))last_pause=i+1;
    }
    if(n<=end)return n;
    if(last_pause)return last_pause;
    if(last_space)return last_space;
    size_t k=end;
    while(k&&((unsigned char)s[k]&0xC0)==0x80)--k;
    return k?k:end;
}
static inline bool pato_pcm_complete(size_t bytes,size_t cap,bool complete){
    return complete&&bytes>=2&&bytes<=cap&&(bytes%2)==0;
}
#endif
