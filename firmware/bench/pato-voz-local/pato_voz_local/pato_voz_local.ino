// SPDX-License-Identifier: GPL-3.0-or-later
// Standalone eSpeak NG bench. No network, no microphone, no prerecorded audio.
#include <Arduino.h>
#include <ESP_I2S.h>
#include <Wire.h>
#include "espeak.h"

static constexpr uint32_t outputHz=48000;
static constexpr int amp=53;
static I2SClass i2s;
static const uint8_t codec_config[][2]={
    {0x0D,0xFA},{0x44,0x08},{0x44,0x08},{0x01,0x30},{0x02,0x00},
    {0x03,0x10},{0x16,0x24},{0x04,0x10},{0x05,0x00},{0x0B,0x00},
    {0x0C,0x00},{0x10,0x1F},{0x11,0x7F},{0x00,0x80},{0x01,0x3F},
    {0x06,0x00},{0x13,0x10},{0x1B,0x0A},{0x1C,0x6A},{0x44,0x08},
    {0x02,0x00},{0x03,0x10},{0x04,0x10},{0x05,0x00},{0x06,0x03},
    {0x07,0x00},{0x08,0xFF},{0x09,0x0C},{0x0A,0x0C},{0x16,0x04},
    {0x17,0xBF},{0x0E,0x02},{0x12,0x00},{0x14,0x1A},{0x0D,0x01},
    {0x15,0x40},{0x37,0x08},{0x45,0x00},{0x32,0xB0},
};

static constexpr int32_t scalePcm(int16_t raw, unsigned gain) {
    const int32_t scaled = int32_t(raw) * int32_t(gain) / 100;
    return scaled < -30000 ? -30000 : (scaled > 30000 ? 30000 : scaled);
}
static_assert(scalePcm(-1000,100)==-1000 && scalePcm(0,100)==0 && scalePcm(1000,100)==1000, "PCM unity gain");
static_assert(scalePcm(-1000,141)==-1410 && scalePcm(0,141)==0 && scalePcm(1000,141)==1410, "PCM boosted gain");
static_assert(scalePcm(-32768,160)==-30000 && scalePcm(32767,160)==30000, "Symmetric PCM ceiling");

class PatoSpeechOut final : public Print {
public:
    uint32_t inputHz=22050,frames=0,epoch=0,firstMs=0;
    unsigned gainPercent=100;
    bool failed=false;
    void reset() { phase=used=frames=0; loByte=0; half=false; failed=false; firstMs=0; epoch=millis(); }
    bool flushPcm() {
        if(used==0)return !failed;
        const size_t bytes=used*sizeof(samples[0]);
        if(i2s.write(reinterpret_cast<uint8_t *>(samples),bytes)!=bytes)failed=true;
        if(!frames && !failed) firstMs=millis()-epoch;
        frames+=used;
        used=0;
        return !failed;
    }
    size_t write(uint8_t b) override { return write(&b,1); }
    size_t write(const uint8_t *p,size_t n) override {
        if(failed)return 0;
        for(size_t i=0;i<n;i++){
            if(!half){loByte=p[i];half=true;continue;}
            const int16_t raw=(int16_t)(loByte|((uint16_t)p[i]<<8));half=false;
            const int16_t value=(int16_t)scalePcm(raw,gainPercent);
            phase+=outputHz;
            while(phase>=inputHz){
                phase-=inputHz;
                samples[used++]=value;
                if(used==sizeof(samples)/sizeof(samples[0])&&!flushPcm())return i;
            }
        }
        return n;
    }
private:
    uint32_t phase=0;
    size_t used=0;
    bool half=false;
    uint8_t loByte=0;
    int16_t samples[480]={};
};
static PatoSpeechOut sink;
static ESpeak voice(sink);
static bool ready=false;
static unsigned activeTimbre=0;
static int rateWpm=150,pitch=53,range=50,wordGap=0,engineVolume=90;
static bool setTimbre(unsigned n) {
    const char *names[]={"pt-br","pt-br+f2","pt-br+m2"};
    if(n>=3||!voice.setVoice(names[n]))return false;
    activeTimbre=n;
    return true;
}
static void applyOptions() {
    voice.setRate(rateWpm);
    voice.setVolume(engineVolume);
    voice.setPitch(pitch);
    voice.setPitchRange(range);
    voice.setWordGap(wordGap);
}
static void reportOptions() {
    Serial.printf("PATO LOCAL TTS SETTINGS timbre=%u gain=%u rate=%d pitch=%d range=%d gap=%d volume=%d\n",
                  activeTimbre,sink.gainPercent,rateWpm,pitch,range,wordGap,engineVolume);
}
static void changeOption(char *args) {
    char *separator=strchr(args,' ');
    if(!separator){Serial.println("PATO LOCAL TTS OPTION ERROR");return;}
    *separator++=0;
    char *end;
    const long n=strtol(separator,&end,10);
    if(end==separator||*end||n<0||n>250){Serial.println("PATO LOCAL TTS OPTION ERROR");return;}
    if(!strcmp(args,"timbre")&&n<=2){if(!setTimbre((unsigned)n)){Serial.println("PATO LOCAL TTS VOICE FAILED");return;}}
    else if(!strcmp(args,"gain")&&n>=70&&n<=160)sink.gainPercent=(unsigned)n;
    else if(!strcmp(args,"rate")&&n>=100&&n<=220)rateWpm=(int)n;
    else if(!strcmp(args,"pitch")&&n>=25&&n<=75)pitch=(int)n;
    else if(!strcmp(args,"range")&&n>=20&&n<=80)range=(int)n;
    else if(!strcmp(args,"gap")&&n<=12)wordGap=(int)n;
    else if(!strcmp(args,"volume")&&n>=50&&n<=100)engineVolume=(int)n;
    else{Serial.println("PATO LOCAL TTS OPTION ERROR");return;}
    applyOptions();reportOptions();
}
static bool profile(unsigned n) {
    if(!setTimbre(n)){Serial.println("PATO LOCAL TTS VOICE FAILED");return false;}
    rateWpm=n==1?145:150;
    pitch=n==1?62:n==2?43:53;
    range=n==1?64:50;
    applyOptions();
    Serial.printf("PATO LOCAL TTS PROFILE %u GAIN %u\n",n,sink.gainPercent);
    return true;
}
static char line[192];
static size_t used=0;
static bool overflow=false;

static bool codecWrite(uint8_t reg,uint8_t val) {
    Wire1.beginTransmission(0x18); Wire1.write(reg); Wire1.write(val);
    return Wire1.endTransmission()==0;
}
static void speak(const char *s) {
    if(!ready||!*s)return;
    digitalWrite(amp,HIGH);
    delay(20);
    sink.reset();
    bool ok=voice.say(s)&&sink.flushPcm();
    static int16_t silence[480]={};
    for(unsigned i=0;i<12;i++)i2s.write(reinterpret_cast<uint8_t *>(silence),sizeof(silence));
    delay(25);
    digitalWrite(amp,LOW);
    Serial.printf("PATO LOCAL TTS %s %lu samples first_ms=%lu\n",ok&&sink.frames?"OK":"ERROR",
                  (unsigned long)sink.frames,(unsigned long)sink.firstMs);
}
void setup() {
    Serial.begin(115200);
    pinMode(amp,OUTPUT);digitalWrite(amp,LOW);
    i2s.setPins(12,10,9,-1,13);
    if(!Wire1.begin(7,8,400000)||
       !i2s.begin(I2S_MODE_STD,outputHz,I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_MONO,I2S_STD_SLOT_LEFT)){
        Serial.println("PATO LOCAL TTS ERROR AUDIO");return;
    }
    for(const auto &x:codec_config)if(!codecWrite(x[0],x[1])){Serial.println("PATO LOCAL TTS ERROR CODEC");return;}
    if(!codecWrite(0x31,0x00)||!codecWrite(0x32,0xbf)){Serial.println("PATO LOCAL TTS ERROR DAC");return;}
    voice.add("/mem/data/pt_dict",espeak_ng_data_pt_dict,espeak_ng_data_pt_dict_len);
    voice.add("/mem/data/lang/pt-BR",espeak_ng_data_lang_roa_pt_BR,espeak_ng_data_lang_roa_pt_BR_len);
    voice.add("/mem/data/lang/pt",espeak_ng_data_lang_roa_pt,espeak_ng_data_lang_roa_pt_len);
    voice.add("/mem/data/voices/!v/f2",espeak_ng_data_voices__v_f2,espeak_ng_data_voices__v_f2_len);
    voice.add("/mem/data/voices/!v/m2",espeak_ng_data_voices__v_m2,espeak_ng_data_voices__v_m2_len);
    if(!voice.begin(40)||!profile(0)){
        Serial.println("PATO LOCAL TTS ERROR VOICE");return;
    }
    sink.inputHz=voice.audioInfo().sample_rate;
    if(sink.inputHz<8000||sink.inputHz>48000){Serial.println("PATO LOCAL TTS ERROR RATE");return;}
    voice.setFlags(espeakCHARS_UTF8);
    ready=true;
    Serial.printf("PATO LOCAL TTS READY PT-BR %lu\n",(unsigned long)sink.inputHz);
}
void loop() {
    while(Serial.available()){
        const int c=Serial.read();
        if(c=='\r')continue;
        if(c=='\n'){
            line[used]=0;
            if(!overflow){
                if(used==1 && line[0]>='0' && line[0]<='2')profile((unsigned)(line[0]-'0'));
                else if(!strcmp(line,"s"))reportOptions();
                else if(used>2 && line[0]=='c' && line[1]==' ')changeOption(line+2);
                else if(!strcmp(line,"p"))speak("Olá! Eu sou o Pato. Minha voz está sendo gerada aqui.");
                else if(used>2 && line[0]=='f' && line[1]==' ')speak(line+2);
            }
            memset(line,0,sizeof line);used=0;overflow=false;
        }else if(c>=32){
            if(used+1<sizeof line)line[used++]=(char)c;
            else overflow=true;
        }
    }
    delay(10);
}
