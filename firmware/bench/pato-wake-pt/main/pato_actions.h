#ifndef PATO_ACTIONS_H
#define PATO_ACTIONS_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
enum { PATO_SCREEN_ACTION=206, PATO_DISPLAY_MAX=96 };
static inline bool pato_display_intent(const char *input) {
    if(!input)return false;
    while(isspace((unsigned char)*input))++input;
    if(!strncasecmp(input,"por favor",9)){
        input+=9;
        while(isspace((unsigned char)*input)||*input==',')++input;
    }
    const char *verbs[]={"mostre","mostra","escreva","escreve","exiba","exibe","coloque","coloca"};
    bool direct=false;
    for(unsigned i=0;i<sizeof verbs/sizeof *verbs;i++){
        size_t n=strlen(verbs[i]);
        if(!strncasecmp(input,verbs[i],n)&&isspace((unsigned char)input[n])){direct=true;break;}
    }
    if(!direct)return false;
    for(const char *p=input;*p;p++){
        if((p==input||isspace((unsigned char)p[-1]))&&!strncasecmp(p,"na tela",7)
           &&(!p[7]||isspace((unsigned char)p[7])||strchr(".,:!?;",p[7])))return true;
    }
    return false;
}
/* Only a direct spoken command opens the drawing tool; chat has no tool access. */
static inline bool pato_drawing_intent(const char *input){
    if(!input)return false;
    while(isspace((unsigned char)*input))++input;
    if(!strncasecmp(input,"por favor",9)){
        input+=9;while(isspace((unsigned char)*input)||*input==',')++input;
    }
    const char *draw[]={"desenhe","desenha"};
    for(unsigned i=0;i<sizeof draw/sizeof *draw;i++){
        size_t n=strlen(draw[i]);
        if(!strncasecmp(input,draw[i],n)&&isspace((unsigned char)input[n]))return true;
    }
    if(!pato_display_intent(input))return false;
    const char *show[]={"mostre","mostra","exiba","exibe","coloque","coloca"};
    for(unsigned i=0;i<sizeof show/sizeof *show;i++){
        size_t n=strlen(show[i]);
        if(strncasecmp(input,show[i],n)||!isspace((unsigned char)input[n]))continue;
        const char *s=input+n;while(isspace((unsigned char)*s))++s;
        return !strncasecmp(s,"um ",3)||!strncasecmp(s,"uma ",4)||
               !strncasecmp(s,"o ",2)||!strncasecmp(s,"a ",2);
    }
    return false;
}
// A limited alphabet for the prototype screen: printable ASCII and
// Latin letters, including the Portuguese accents encoded in UTF-8.
static inline bool pato_display_valid(const char *s) {
    if(!s)return false;
    const size_t n=strlen(s);
    if(!n||n>PATO_DISPLAY_MAX)return false;
    bool nonblank=false;
    for(size_t i=0;i<n;){
        unsigned char c=(unsigned char)s[i++];
        if(c>=0x20&&c<=0x7e){if(c!=' ')nonblank=true;continue;}
        if(c==0xc3&&i<n){
            unsigned char tail=(unsigned char)s[i++];
            if(tail>=0x80&&tail<=0xbf){nonblank=true;continue;}
        }
        return false;
    }
    return nonblank;
}
static inline bool pato_append_fragment(char *dst,size_t cap,const char *part) {
    if(!part)return true;
    const size_t used=strlen(dst),n=strlen(part);
    if(used>=cap||n>=cap-used)return false;
    memcpy(dst+used,part,n+1);
    return true;
}
#endif
