/* Claude Messages routing for the bench build. Included by pato_stt.c to reuse
 * the existing Wi-Fi and volatile four-turn history. No credential in build. */
#define PATO_HAIKU "claude-haiku-5-5"
#define PATO_OPUS "claude-opus-5-5"
#define PATO_CLAUDE_ESCALATE 208
static const char pato_claude_prompt[] =
    "Você é o Pato, um robô simpático. Responda em português do Brasil em até duas frases curtas, como fala. "
    "Sem Markdown, listas ou emojis. Escreva números por extenso e admita quando não souber.";
static const char pato_claude_route_prompt[] =
    "Você é o Pato, um robô simpático. Responda em português do Brasil em até duas frases curtas, como fala. "
    "Sem Markdown, listas ou emojis. Escreva números por extenso. Use aprofundar, sem texto, só quando a pergunta "
    "realmente exigir análise complexa com várias etapas; não para conversa casual, fatos simples ou pedidos triviais.";
static const char pato_claude_escalate[] =
    "{\"name\":\"aprofundar\",\"description\":\"Encaminha esta pergunta complexa ao modelo de raciocínio mais capaz.\","
    "\"input_schema\":{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}}";

static const char *opus_override(const char *s) {
    while(*s==' ')++s;
    const char *const prefixes[]={"modo complexo","use o opus","usar opus"};
    for(unsigned i=0;i<sizeof prefixes/sizeof *prefixes;++i){
        size_t n=strlen(prefixes[i]);
        if(!strncasecmp(s,prefixes[i],n)&&s[n]&&strchr(" ,:.-",s[n])){
            const char *p=s+n;
            while(*p&&strchr(" ,:.-",*p))++p;
            if(*p)return p;
        }
    }
    return NULL;
}
enum { CLAUDE_BODY_MAX=16384 };
typedef struct {char body[CLAUDE_BODY_MAX];size_t n;bool overflow;} claude_response;
static esp_err_t claude_receive(esp_http_client_event_t *e){
    claude_response *r=e->user_data;
    if(e->event_id!=HTTP_EVENT_ON_DATA||e->data_len<=0)return ESP_OK;
    const size_t n=(size_t)e->data_len;
    if(n>sizeof r->body-1-r->n){r->overflow=true;return ESP_OK;}
    memcpy(r->body+r->n,e->data,n);r->n+=n;r->body[r->n]=0;
    return ESP_OK;
}
static const char *jstr(const cJSON *j,const char *name){
    return cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(j,name));
}
static bool claude_tools(cJSON *root,bool drawing,bool escalate){
    if(!drawing&&!escalate)return true;
    cJSON *tools=cJSON_AddArrayToObject(root,"tools");
    if(!tools)return false;
    cJSON *tool=NULL;
    if(drawing){
        cJSON *old=cJSON_Parse(drawing_tool);
        const cJSON *fn=cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(old,0),"function");
        cJSON *schema=cJSON_Duplicate(cJSON_GetObjectItemCaseSensitive(fn,"parameters"),true);
        cJSON_Delete(old);
        if(!schema)return false;
        tool=cJSON_CreateObject();
        if(!tool||!cJSON_AddStringToObject(tool,"name","mostrar_desenho")||
            !cJSON_AddStringToObject(tool,"description","Mostra temporariamente formas na tela do Pato.")||
            !cJSON_AddItemToObject(tool,"input_schema",schema)){
            cJSON_Delete(tool);cJSON_Delete(schema);return false;
        }
        cJSON *choice=cJSON_AddObjectToObject(root,"tool_choice");
        if(!choice||!cJSON_AddStringToObject(choice,"type","tool")||
            !cJSON_AddStringToObject(choice,"name","mostrar_desenho")||
            !cJSON_AddBoolToObject(choice,"disable_parallel_tool_use",true)){
            cJSON_Delete(tool);return false;
        }
    }else{
        tool=cJSON_Parse(pato_claude_escalate);
    }
    if(!tool)return false;
    if(!cJSON_AddItemToArray(tools,tool)){cJSON_Delete(tool);return false;}
    return true;
}
static int claude_extract(const cJSON *j,bool drawing,bool opus,bool escalate,char *out,size_t cap){
    const cJSON *blocks=cJSON_GetObjectItemCaseSensitive(j,"content"),*b,*tool=NULL;
    const char *reason=jstr(j,"stop_reason");
    if(!reason||!cJSON_IsArray(blocks))return -5;
    const char *speed=jstr(cJSON_GetObjectItemCaseSensitive(j,"usage"),"speed");
    if(opus&&(!speed||strcmp(speed,"fast")))return -7;
    size_t used=0;
    cJSON_ArrayForEach(b,blocks){
        const char *type=jstr(b,"type");
        if(!type)continue;
        if(!strcmp(type,"tool_use")){if(tool)return -5;tool=b;continue;}
        if(!drawing&&!strcmp(type,"text")){
            const char *v=jstr(b,"text");
            if(!v)continue;
            const size_t n=strlen(v);
            if(n>=cap-used)return -5;
            memcpy(out+used,v,n+1);used+=n;
        }
    }
    if(tool){
        if(strcmp(reason,"tool_use"))return -5;
        const char *name=jstr(tool,"name");
        const cJSON *input=cJSON_GetObjectItemCaseSensitive(tool,"input");
        if(!name||!cJSON_IsObject(input))return -5;
        if(escalate&&!drawing&&!strcmp(name,"aprofundar")&&!input->child)return PATO_CLAUDE_ESCALATE;
        if(drawing&&!strcmp(name,"mostrar_desenho")){
            char *args=cJSON_PrintUnformatted(input);
            pato_scene scene;
            const bool ok=args&&pato_drawing_parse(args,&scene)&&pato_drawing_publish(&scene);
            cJSON_free(args);
            if(ok){printf("PATO DRAW QUEUED seconds=%u shapes=%u\n",(unsigned)scene.seconds,(unsigned)scene.n);return PATO_DRAW_ACTION;}
        }
        return -5;
    }
    return (!drawing&&used&&!strcmp(reason,"end_turn"))?200:-5;
}
static int claude_attempt(const char *question,bool drawing,bool opus,bool escalate,char *out,size_t cap){
    int code=-4;
    esp_http_client_handle_t client=NULL;
    claude_response *r=NULL;
    cJSON *reply=NULL,*root=cJSON_CreateObject();
    char *body=NULL;out[0]=0;
    const char *model=opus?PATO_OPUS:PATO_HAIKU;
    if(!root)goto done;
    if(!cJSON_AddStringToObject(root,"model",model)||
        !cJSON_AddNumberToObject(root,"max_tokens",drawing?2200:opus?1024:256)||
        !cJSON_AddStringToObject(root,"system",drawing?drawing_prompt:
            escalate?pato_claude_route_prompt:pato_claude_prompt))goto done;
    if(opus){if(!cJSON_AddStringToObject(root,"speed","fast"))goto done;}
    else{
        cJSON *thinking=cJSON_AddObjectToObject(root,"thinking");
        if(!thinking||!cJSON_AddStringToObject(thinking,"type","disabled"))goto done;
    }
    cJSON *messages=cJSON_AddArrayToObject(root,"messages");
    if(!messages||!claude_tools(root,drawing,escalate))goto done;
    for(unsigned i=0;!drawing&&i<history_count;i++)
        if(!llm_msg(messages,"user",history[i].user)||!llm_msg(messages,"assistant",history[i].answer))goto done;
    if(!llm_msg(messages,"user",question))goto done;
    body=cJSON_PrintUnformatted(root);
    r=heap_caps_calloc(1,sizeof *r,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!body||!r)goto done;
    const esp_http_client_config_t cfg={
        .url="https://api.anthropic.com/v1/messages",.method=HTTP_METHOD_POST,
        .crt_bundle_attach=esp_crt_bundle_attach,.disable_auto_redirect=true,
        .buffer_size=2048,.buffer_size_tx=4096,.timeout_ms=opus?18000:12000,
        .event_handler=claude_receive,.user_data=r};
    client=esp_http_client_init(&cfg);
    if(!client||
        esp_http_client_set_header(client,"x-api-key",claude_key)!=ESP_OK||
        esp_http_client_set_header(client,"anthropic-version","2026-10-21")!=ESP_OK||
        esp_http_client_set_header(client,"Content-Type","application/json")!=ESP_OK||
        esp_http_client_set_post_field(client,body,(int)strlen(body))!=ESP_OK)goto done;
    const esp_err_t err=esp_http_client_perform(client);
    if(err!=ESP_OK){code=-6;goto done;}
    code=esp_http_client_get_status_code(client);
    if(code==200){
        reply=r->overflow||strstr(r->body,"\\u0000")?NULL:cJSON_ParseWithOpts(r->body,NULL,true);
        code=claude_extract(reply,drawing,opus,escalate,out,cap);
    }
done:
    if(client)esp_http_client_cleanup(client);
    if(body){scrub(body,strlen(body));cJSON_free(body);}
    if(r){scrub(r,sizeof *r);free(r);}
    cJSON_Delete(root);cJSON_Delete(reply);
    printf("PATO CLAUDE model=%s mode=%s action=%s status=%d\n",model,opus?"fast-request":"standard",drawing?"draw":"chat",code);
    return code;
}
static int claude_reply(const char *question,char *out,size_t cap,pato_sentence_fn emit,void *ctx){
    const char *forced=opus_override(question);
    const char *q=forced?forced:question;
    const bool drawing=pato_drawing_intent(q);
    int code=claude_attempt(q,drawing,forced&&!drawing,!forced&&!drawing,out,cap);
    bool went_opus=forced&&!drawing;
    if(code==PATO_CLAUDE_ESCALATE){
        went_opus=true;
        code=claude_attempt(q,false,true,false,out,cap);
    }
    if(went_opus&&(code==429||code==529||code==-7||code==-6))
        code=claude_attempt(q,false,false,false,out,cap);
    if(code==200){
        size_t n=strlen(out);
        if(!emit(ctx,out,n))return -6;
        if(strlen(q)<sizeof history[0].user&&n<sizeof history[0].answer){
            if(history_count==4){memmove(history,history+1,3*sizeof history[0]);--history_count;}
            scrub(&history[history_count],sizeof history[0]);
            memcpy(history[history_count].user,q,strlen(q)+1);
            memcpy(history[history_count].answer,out,n+1);++history_count;
        }
    }
    return code;
}
