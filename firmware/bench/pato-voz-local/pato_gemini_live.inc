/* Bench-only Gemini Live mode. Whole-turn input in one WebSocket message,
 * optionally fragmented at the transport layer; output is verified before I2S.
 * No raw speech, model text, API keys or server error bodies in serial logs. */
#define GHOST "generativelanguage.googleapis.com"
#define GPATH "/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent"
enum { GFRAME=3072,GJSON=65536,GVOICE=768000,GMAX_INPUT=240000 };
static char gemini_answer[384];
static bool gemini_pending;
bool pato_gemini_take_answer(char *out,size_t cap){
    if(!gemini_pending||!cap)return false;
    gemini_pending=false;
    snprintf(out,cap,"%s",gemini_answer);
    wipe(gemini_answer,sizeof gemini_answer);
    return true;
}
static bool gsend(esp_transport_handle_t ws,char *p,size_t count){
    for(size_t off=0;off<count;){
        size_t n=count-off>GFRAME?GFRAME:count-off;
        int code=off?WS_TRANSPORT_OPCODES_CONT:WS_TRANSPORT_OPCODES_TEXT;
        if(off+n==count)code|=WS_TRANSPORT_OPCODES_FIN;
        if(esp_transport_ws_send_raw(ws,code,p+off,(int)n,5000)!=(int)n)return false;
        off+=n;
    }
    return true;
}
static int grecv(esp_transport_handle_t ws,char *out,size_t cap,int64_t until){
    size_t got=0,left=0;
    bool fin=false,have_frame=false;
    int opcode=0;
    while(esp_timer_get_time()<until){
        size_t room=cap-1-got;
        if(!room)return -1;
        int n=esp_transport_read(ws,out+got,(int)(room>GFRAME?GFRAME:room),1000);
        if(n<0)return -1;
        if(!n){vTaskDelay(1);continue;}
        if(!left){
            int len=esp_transport_ws_get_read_payload_len(ws);
            opcode=esp_transport_ws_get_read_opcode(ws)&0x0f;
            fin=esp_transport_ws_get_fin_flag(ws);
            if(len<n)return -1;
            left=(size_t)len;
            if(opcode==WS_TRANSPORT_OPCODES_CLOSE)return -1;
            if(opcode==WS_TRANSPORT_OPCODES_PING){
                if(left!=(size_t)n||esp_transport_ws_send_raw(ws,WS_TRANSPORT_OPCODES_PONG|WS_TRANSPORT_OPCODES_FIN,out+got,n,1500)!=n)return -1;
                left=0;continue;
            }
            if(opcode==WS_TRANSPORT_OPCODES_PONG){if(left!=(size_t)n)return -1;left=0;continue;}
            if((!have_frame&&opcode!=WS_TRANSPORT_OPCODES_TEXT&&opcode!=WS_TRANSPORT_OPCODES_BINARY)||
               (have_frame&&opcode!=WS_TRANSPORT_OPCODES_CONT))return -1;
            have_frame=true;
        }
        if((size_t)n>left)return -1;
        got+=(size_t)n;left-=(size_t)n;
        if(!left&&fin){out[got]=0;return (int)got;}
    }
    return 0;
}
static void gappend(char *out,size_t cap,const char *t){
    if(!t||!cap)return;
    const size_t n=strlen(out);
    const size_t remaining=cap-1-n;
    size_t take=strlen(t);
    if(take>remaining){
        take=remaining;
        while(take&&((unsigned char)t[take]&0xc0)==0x80)--take;
    }
    memcpy(out+n,t,take);out[n+take]=0;
}
static const char *gstr(const cJSON *j,const char *key){
    return cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(j,key));
}
static bool gdecode(const cJSON *msg,uint8_t *audio,size_t *num,size_t cap,
                    char *heard,size_t heard_cap,char *reply,size_t reply_cap,
                    bool *complete){
    if(!msg||cJSON_GetObjectItemCaseSensitive(msg,"error"))return false;
    const cJSON *d=cJSON_GetObjectItemCaseSensitive(msg,"serverContent");
    if(!d)return true;
    if(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(d,"interrupted")))return false;
    gappend(heard,heard_cap,gstr(cJSON_GetObjectItemCaseSensitive(d,"inputTranscription"),"text"));
    gappend(reply,reply_cap,gstr(cJSON_GetObjectItemCaseSensitive(d,"outputTranscription"),"text"));
    const cJSON *model=cJSON_GetObjectItemCaseSensitive(d,"modelTurn"),*part;
    cJSON_ArrayForEach(part,cJSON_GetObjectItemCaseSensitive(model,"parts")){
        const cJSON *in=cJSON_GetObjectItemCaseSensitive(part,"inlineData");
        if(!in)continue;
        const char *mime=gstr(in,"mimeType"),*data=gstr(in,"data");
        if(!mime||strncmp(mime,"audio/pcm",9)||!strstr(mime,"rate=24000")||!data)return false;
        size_t decoded=0;
        if(mbedtls_base64_decode(audio+*num,cap-*num,&decoded,(const unsigned char*)data,strlen(data))!=0)return false;
        *num+=decoded;
    }
    *complete=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(d,"generationComplete"))||
        cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(d,"turnComplete"));
    return true;
}
static int gplay(const uint8_t *audio,size_t num,int64_t started){
    if(!audio_prepare())return 0;
    pm_state *state=calloc(1,sizeof *state);
    if(!state)return 0;
    state->rate=24000;
    pato_audio_wait();
    audio_label="gemini-live";audio_started=started;
    atomic_store(&audio_failed,false);
    audio_in_flight=true;
    xTaskNotifyGive(audio_task);
    bool ok=true;
    for(size_t i=0;i<num;i+=BLOCK){
        size_t n=num-i>BLOCK?BLOCK:num-i;
        if(!push_pcm(state,audio+i,n)){ok=false;break;}
    }
    const unsigned char end=0;
    xMessageBufferSend(audio_ring,&end,1,portMAX_DELAY);
    pato_audio_wait();
    ok=ok&&!state->have_lo&&!atomic_load(&audio_failed)&&audio_first;
    wipe(state,sizeof *state);free(state);
    return ok?1:audio_first?-1:0;
}
static int gemini_turn(const int16_t *input,size_t n,char *text,size_t cap){
    const char *key=pato_gemini_live_key();
    gemini_pending=false;wipe(gemini_answer,sizeof gemini_answer);
    if(!key||!n||n>GMAX_INPUT||cap<24)return -1;
    static const char pre[]="{\"clientContent\":{\"turnComplete\":true,\"turns\":[{\"role\":\"user\",\"parts\":[{\"inlineData\":{\"mimeType\":\"audio/pcm;rate=16000\",\"data\":\"";
    static const char post[]="\"}}]}]}}";
    char setup[]="{\"setup\":{\"model\":\"models/gemini-4-live\",\"generationConfig\":{\"responseModalities\":[\"AUDIO\"]},"
        "\"systemInstruction\":{\"parts\":[{\"text\":\"Você é o Pato, um robô simpático. Responda em voz alta em português do Brasil em uma ou duas frases curtas. Não diga que executou ações físicas ou desenhos.\"}]},"
        "\"realtimeInputConfig\":{\"automaticActivityDetection\":{\"disabled\":false}},\"inputAudioTranscription\":{},\"outputAudioTranscription\":{}}}";
    const size_t bcap=sizeof pre-1+4*((2*n+2)/3)+sizeof post;
    char *body=heap_caps_malloc(bcap,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    char *buf=heap_caps_malloc(GJSON,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    uint8_t *audio=heap_caps_malloc(GVOICE,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    esp_transport_handle_t tls=NULL,ws=NULL;
    char header[280]={0};
    int ret=-1,upgrade=0;
    const int64_t started=esp_timer_get_time();
    int64_t sent=0;
    size_t num=0,encoded=0;
    const char *phase="memory";
    bool ready=false,done=false;
    if(!body||!buf||!audio)goto end;
    memcpy(body,pre,sizeof pre-1);
    if(mbedtls_base64_encode((unsigned char*)body+sizeof pre-1,bcap-(sizeof pre-1),
            &encoded,(const unsigned char*)input,2*n)!=0)goto end;
    memcpy(body+sizeof pre-1+encoded,post,sizeof post);
    phase="connect";
    tls=esp_transport_ssl_init();
    if(!tls)goto end;
    esp_transport_ssl_crt_bundle_attach(tls,esp_crt_bundle_attach);
    ws=esp_transport_ws_init(tls);
    if(!ws)goto end;
    snprintf(header,sizeof header,"x-goog-api-key: %s\r\n",key);
    const esp_transport_ws_config_t cfg={.ws_path=GPATH,.headers=header,.propagate_control_frames=true};
    if(esp_transport_ws_set_config(ws,&cfg)!=ESP_OK)goto end;
    wipe(header,sizeof header);
    int conn=esp_transport_connect(ws,GHOST,443,8500);
    upgrade=esp_transport_ws_get_upgrade_request_status(ws);
    if(conn<0)goto end;
    phase="setup";
    if(!gsend(ws,setup,strlen(setup)))goto end;
    const int64_t hello_until=esp_timer_get_time()+7000000;
    while(!ready){
        if(grecv(ws,buf,GJSON,hello_until)<=0)goto end;
        cJSON *j=cJSON_ParseWithOpts(buf,NULL,true);
        const bool invalid=!j||cJSON_GetObjectItemCaseSensitive(j,"error");
        ready=j&&cJSON_GetObjectItemCaseSensitive(j,"setupComplete");
        cJSON_Delete(j);
        if(invalid)goto end;
    }
    phase="send";
    if(!gsend(ws,body,sizeof pre-1+encoded+sizeof post-1))goto end;
    sent=esp_timer_get_time();
    wipe(body,bcap);free(body);body=NULL;
    phase="receive";
    text[0]=0;
    int64_t until=sent+16000000;
    bool first=false;
    while(!done){
        if(grecv(ws,buf,GJSON,until)<=0)goto end;
        if(strstr(buf,"\\u0000"))goto end;
        cJSON *j=cJSON_ParseWithOpts(buf,NULL,true);
        bool ok=gdecode(j,audio,&num,GVOICE,text,cap,gemini_answer,sizeof gemini_answer,&done);
        cJSON_Delete(j);
        if(!ok)goto end;
        if(num&&!first){first=true;printf("PATO GEMINI LIVE FIRST_AUDIO ms=%lld\n",(long long)((esp_timer_get_time()-sent)/1000));}
    }
    if(num<2||(num&1))goto end;
    // Free TLS and request memory before starting I2S.
    esp_transport_close(ws);esp_transport_destroy(ws);ws=NULL;
    esp_transport_destroy(tls);tls=NULL;
    phase="play";
    const int played=gplay(audio,num,started);
    if(!played)goto end;
    if(!text[0])snprintf(text,cap,"Pergunta por voz.");
    if(!gemini_answer[0])snprintf(gemini_answer,sizeof gemini_answer,"Resposta em áudio.");
    gemini_pending=true;
    ret=200;
    printf("PATO GEMINI LIVE PLAY result=%d bytes=%u\n",played,(unsigned)num);
end:
    if(ws){esp_transport_close(ws);esp_transport_destroy(ws);}
    if(tls)esp_transport_destroy(tls);
    if(body){wipe(body,bcap);free(body);}
    if(buf){wipe(buf,GJSON);free(buf);}
    if(audio){wipe(audio,num);free(audio);}
    wipe(header,sizeof header);
    if(ret!=200){
        text[0]=0;
        wipe(gemini_answer,sizeof gemini_answer);
        printf("PATO GEMINI LIVE ERROR phase=%s upgrade=%d\n",phase,upgrade);
    }
    return ret;
}
