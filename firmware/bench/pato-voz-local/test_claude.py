"""Host test for the firmware's actual Claude extractor; uses synthetic API fixtures."""
import pathlib, subprocess, sys, tempfile
p=pathlib.Path(__file__).resolve().parent
src=(p/'pato_claude.inc').read_text()
def between(a,b):return src[src.index(a):src.index(b)]
harness=r'''
#include "pato_drawing.h"
#include "cJSON.h"
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
static pato_scene scene_taken;
bool pato_drawing_publish(const pato_scene *s){scene_taken=*s;return true;}
#define PATO_CLAUDE_ESCALATE 208
'''
harness+=between('static const char *opus_override','enum { CLAUDE_BODY_MAX')
harness+=between('static const char *jstr','static bool claude_tools')
harness+=between('static int claude_extract','static int claude_attempt')
harness+=r'''
int main(int argc,char **argv){
    assert(argc==2);
    assert(!strcmp(opus_override("Modo complexo: um teste"),"um teste"));
    assert(!opus_override("Modo complexo"));
    assert(!opus_override("O que é modo complexo?"));
    FILE *f=fopen(argv[1],"rb");assert(f);
    char buf[65536]={0}, ans[384]={0};
    assert(fread(buf,1,sizeof(buf)-1,f)>0); fclose(f);
    cJSON *j=cJSON_Parse(buf);assert(j);
    assert(claude_extract(cJSON_GetObjectItemCaseSensitive(j,"simples"),false,false,true,ans,sizeof ans)==200);
    memset(ans,0,sizeof ans);
    assert(claude_extract(cJSON_GetObjectItemCaseSensitive(j,"complexo"),false,false,true,ans,sizeof ans)==PATO_CLAUDE_ESCALATE);
    memset(ans,0,sizeof ans);
    assert(claude_extract(cJSON_GetObjectItemCaseSensitive(j,"desenho"),true,false,false,ans,sizeof ans)==PATO_DRAW_ACTION);
    assert(scene_taken.seconds==4&&scene_taken.n);
    memset(ans,0,sizeof ans);
    assert(claude_extract(cJSON_GetObjectItemCaseSensitive(j,"opus"),false,true,false,ans,sizeof ans)==200);
    memset(ans,0,sizeof ans);
    assert(claude_extract(cJSON_GetObjectItemCaseSensitive(j,"simples"),false,true,false,ans,sizeof ans)==-7);
    cJSON_Delete(j);
    puts("Claude: resposta, escalonamento, desenho, fast confirmado e rejeição da velocidade padrão OK");
}
'''
with tempfile.TemporaryDirectory() as d:
    p_c=pathlib.Path(d)/'test.c';p_c.write_text(harness)
    exe=pathlib.Path(d)/'test'
    inc=sys.argv[1]
    subprocess.run(['cc','-Wall','-Wextra','-Werror','-I'+str(p),'-I'+inc,str(p_c),str(p/'pato_drawing.c'),inc+'/cJSON.c','-lm','-o',str(exe)],check=True)
    subprocess.run([exe,sys.argv[2]],check=True)
