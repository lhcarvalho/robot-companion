#include "pato_voice_order.h"
#include <assert.h>
#include <string.h>
static unsigned idx, terminal;
static int outcome;
static int simulate(const char *text,int64_t started,unsigned mode){
  static const unsigned expected[]={6,7,4,5};
  assert(!strcmp(text,"resposta")&&started==8);
  assert(idx<4 && mode==(expected[idx]|PATO_VOICE_LIVE_FLAG));
  idx++;
  return idx==terminal?outcome:0;
}
int main(void){
 for(terminal=1;terminal<=4;terminal++){
   idx=0;outcome=1;assert(pato_preferred_cloud_speak("resposta",8,simulate)==1&&idx==terminal);
   idx=0;outcome=-1;assert(pato_preferred_cloud_speak("resposta",8,simulate)==-1&&idx==terminal);
 }
 idx=0;
 assert(pato_preferred_cloud_speak("resposta",8,simulate)==0&&idx==4);
}
