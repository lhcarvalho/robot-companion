#include "pato_sse.h"
#include <assert.h>
static bool got(void *p,const char *s){int *n=p;assert(!strcmp(s,*n?"[DONE]":"{\"a\":1}"));++*n;return true;}
int main(void){
 const char *data=": OPENROUTER PROCESSING\r\ndata: {\"a\":1}\n\ndata: [DONE]\r\n";
 for(size_t step=1;step<strlen(data);step++){
   pato_sse s={0};int count=0;size_t size=strlen(data);
   for(size_t i=0;i<size;i+=step) assert(pato_sse_feed(&s,data+i,size-i<step?size-i:step,got,&count));
   assert(count==2);
 }
 pato_sse large={0}; char excess[4096];memset(excess,'X',sizeof excess);
 assert(!pato_sse_feed(&large,excess,sizeof excess,got,0));
 assert(pato_first_boundary("Uma frase comprida aqui.",24)==0);
 const char *both="Uma frase comprida aqui. Outra";
 assert(pato_first_boundary(both,strlen(both))==24);
 return 0;
}
