#ifndef PATO_SSE_H
#define PATO_SSE_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
typedef bool (*pato_sse_event)(void *,const char *);
#ifndef PATO_SSE_LINE_CAP
#define PATO_SSE_LINE_CAP 4096
#endif
typedef struct { char line[PATO_SSE_LINE_CAP]; size_t used; bool failed; } pato_sse;
static inline bool pato_sse_dispatch(pato_sse *s,pato_sse_event cb,void *ctx) {
    if(s->used&&s->line[s->used-1]=='\r') --s->used;
    s->line[s->used]=0;
    if(!strncmp(s->line,"data:",5)) {
        const char *p=s->line+5;
        while(*p==' '||*p=='\t')++p;
        if(*p&&!cb(ctx,p))return false;
    }
    s->used=0;
    return true;
}
static inline bool pato_sse_feed(pato_sse *s,const char *p,size_t n,pato_sse_event cb,void *ctx) {
    if(s->failed)return false;
    while(n--) {
        char c=*p++;
        if(c=='\n') { if(!pato_sse_dispatch(s,cb,ctx))return !(s->failed=true); }
        else if(s->used+1<sizeof s->line)s->line[s->used++]=c;
        else return !(s->failed=true);
    }
    return true;
}
static inline size_t pato_first_boundary(const char *s,size_t n) {
    for(size_t i=19;i<n;i++){
        if(s[i]=='\n')return i;
        if((s[i]=='.'||s[i]=='!'||s[i]=='?') && i+1<n && (s[i+1]==' '||s[i+1]=='\r'||s[i+1]=='\n'||s[i+1]=='\t'))return i+1;
    }
    return 0;
}
#endif
