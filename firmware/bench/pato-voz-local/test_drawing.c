#include "pato_drawing.h"
#include "pato_actions.h"
#include "cJSON.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint16_t raster[PATO_DRAW_WIDTH*PATO_DRAW_HEIGHT+2];
static uint16_t pixel(int x,int y){return raster[1+y*PATO_DRAW_WIDTH+x];}
int main(int argc,char **argv){
    assert(pato_drawing_intent("Desenhe um coração por quatro segundos."));
    assert(pato_drawing_intent("Por favor, mostra um carro na tela."));
    assert(!pato_drawing_intent("Como se desenha um coração?"));
    assert(!pato_drawing_intent("Escreva bom dia na tela."));
    pato_scene scene;
    const char *s="{\"duracao_s\":%s,\"fundo\":\"azul\",\"formas\":["
        "{\"tipo\":\"circulo\",\"x\":50,\"y\":50,\"raio\":18,\"cor\":\"amarelo\"},"
        "{\"tipo\":\"linha\",\"de\":[50,0],\"ate\":[50,20],\"espessura\":2,\"cor\":\"vermelho\"}]}";
    char buf[4096];
    const char *bad[]={"0","11","1.5","1e9999","null","\"4\""};
    for(unsigned i=0;i<sizeof bad/sizeof *bad;i++){
        snprintf(buf,sizeof buf,s,bad[i]);assert(!pato_drawing_parse(buf,&scene));
    }
    snprintf(buf,sizeof buf,s,"1");assert(pato_drawing_parse(buf,&scene)&&scene.seconds==1);
    snprintf(buf,sizeof buf,s,"10");assert(pato_drawing_parse(buf,&scene)&&scene.seconds==10);
    raster[0]=0x5aa5;raster[sizeof raster/sizeof *raster-1]=0x5aa5;
    pato_drawing_raster(&scene,raster+1);
    assert(pixel(160,120)==scene.form[0].color);
    assert(pixel(160,25)==scene.form[1].color);
    assert(pixel(20,120)==scene.background);
    assert(pixel(160,230)==scene.background);
    assert(raster[0]==0x5aa5&&raster[sizeof raster/sizeof *raster-1]==0x5aa5);
    strcat(buf," {}");assert(!pato_drawing_parse(buf,&scene));
    assert(!pato_drawing_parse("{\"duracao_s\":4,\"duracao_s\":5,\"fundo\":\"azul\",\"formas\":[]}",&scene));
    assert(!pato_drawing_parse("{\"duracao_s\":4,\"fundo\":\"azul\\u0000red\",\"formas\":[]}",&scene));
    assert(!pato_drawing_parse("[[[[[[[[]]]]]]]]",&scene));
    assert(!pato_drawing_parse("{\"duracao_s\":4,\"fundo\":\"azul\",\"formas\":[{\"tipo\":\"circulo\",\"cor\":\"verde\",\"x\":101,\"y\":50,\"raio\":15}]}",&scene));
    assert(!pato_drawing_parse("{\"duracao_s\":4,\"fundo\":\"azul\",\"formas\":[{\"tipo\":\"svg\",\"cor\":\"verde\"}]}",&scene));
    assert(!pato_drawing_parse("{\"duracao_s\":4,\"fundo\":\"azul\",\"formas\":[{\"tipo\":\"poligono\",\"cor\":\"verde\",\"pontos\":[[1,1],[2,2]]}]}",&scene));
    if(argc==2){
        FILE *fp=fopen(argv[1],"rb");assert(fp);
        assert(!fseek(fp,0,SEEK_END));long n=ftell(fp);assert(n>0&&n<100000);rewind(fp);
        char *json=calloc((size_t)n+1,1);assert(json&&fread(json,1,(size_t)n,fp)==(size_t)n);
        fclose(fp);
        cJSON *data=cJSON_Parse(json),*entry;
        free(json);
        const cJSON *tests=cJSON_GetObjectItemCaseSensitive(data,"testes");
        assert(cJSON_IsObject(tests)&&cJSON_GetArraySize(tests)==4);
        cJSON_ArrayForEach(entry,tests){
            char *a=cJSON_PrintUnformatted(cJSON_GetObjectItemCaseSensitive(entry,"argumentos"));
            assert(a&&pato_drawing_parse(a,&scene)&&scene.seconds==4);
            pato_drawing_raster(&scene,raster+1);
            assert(raster[0]==0x5aa5&&raster[sizeof raster/sizeof *raster-1]==0x5aa5);
            printf("Luna: %s passou (%u formas)\n",entry->string,scene.n);
            cJSON_free(a);
        }
        cJSON_Delete(data);
    }
    puts("Desenhos: intenção, limites, parser e raster OK");
}
