"""Host parsing test: repack a PCM WAV response in representative Live envelopes."""
import base64,json,pathlib,subprocess,sys,tempfile,wave
p=pathlib.Path(__file__).resolve().parent
s=(p/'pato_gemini_live.inc').read_text()
parser=s[s.index('static void gappend'):s.index('static int gplay')]
hdr=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "cJSON.h"
#include "mbedtls/base64.h"
'''
driver=r'''
int main(int argc,char **argv){
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb");assert(f);
    char line[65536],heard[384]={0},reply[384]={0};
    static uint8_t audio[768000];
    size_t bytes=0;bool done=false;
    while(fgets(line,sizeof line,f)){
        cJSON *j=cJSON_ParseWithOpts(line,NULL,true);
        assert(gdecode(j,audio,&bytes,sizeof audio,heard,sizeof heard,reply,sizeof reply,&done));
        cJSON_Delete(j);
    }
    fclose(f);
    assert(done&&bytes>1000&&bytes%2==0&&!strcmp(heard,"Pergunta de teste.")&&!strcmp(reply,"Resposta completa."));
    assert(audio[0]==0xab&&audio[1]==0xcd);
    cJSON *j=cJSON_Parse("{\"serverContent\":{\"interrupted\":true}}");
    assert(!gdecode(j,audio,&bytes,sizeof audio,heard,sizeof heard,reply,sizeof reply,&done));
    cJSON_Delete(j);
    j=cJSON_Parse("{\"serverContent\":{\"modelTurn\":{\"parts\":[{\"inlineData\":{\"mimeType\":\"audio/pcm;rate=16000\",\"data\":\"AQI=\"}}]}}}");
    assert(!gdecode(j,audio,&bytes,sizeof audio,heard,sizeof heard,reply,sizeof reply,&done));
    cJSON_Delete(j);
    j=cJSON_Parse("{\"serverContent\":{\"modelTurn\":{\"parts\":[{\"inlineData\":{\"mimeType\":\"audio/pcm;rate=24000\",\"data\":\"not b64\"}}]}}}");
    assert(!gdecode(j,audio,&bytes,sizeof audio,heard,sizeof heard,reply,sizeof reply,&done));
    cJSON_Delete(j);
    puts("Gemini: PCM, transcrição, fim do turno e rejeições OK");
}
'''
with tempfile.TemporaryDirectory() as d:
    q=pathlib.Path(d)
    with wave.open(sys.argv[3],'rb') as w:
        assert w.getframerate()==24000 and w.getsampwidth()==2 and w.getnchannels()==1
        pcm=bytes([0xab,0xcd])+w.readframes(w.getnframes())[2:]
    msgs=[{'serverContent':{'inputTranscription':{'text':'Pergunta de teste.'}}}]
    for k in range(0,len(pcm),4096):
        blob={'mimeType':'audio/pcm;rate=24000','data':base64.b64encode(pcm[k:k+4096]).decode()}
        msgs.append({'serverContent':{'modelTurn':{'parts':[{'inlineData':blob}]}}})
    msgs.extend([{'serverContent':{'outputTranscription':{'text':'Resposta completa.'}}},{'serverContent':{'generationComplete':True}}])
    (q/'fixture').write_text(''.join(json.dumps(x)+'\n' for x in msgs))
    (q/'test.c').write_text(hdr+parser+driver)
    cj,m=sys.argv[1:3]
    subprocess.run(['cc','-Wall','-Wextra','-Werror','-I'+cj,'-I'+m+'/include',str(q/'test.c'),cj+'/cJSON.c',m+'/library/base64.c','-lm','-o',str(q/'test')],check=True)
    subprocess.run([str(q/'test'),str(q/'fixture')],check=True)
