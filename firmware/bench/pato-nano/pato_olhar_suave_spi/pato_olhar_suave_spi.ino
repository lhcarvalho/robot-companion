#include <Arduino.h>
#include <SPI.h>

#include <driver/touch_sens.h>
#include <soc/touch_sensor_channel.h>
static touch_sensor_handle_t probe_ctl;
static touch_channel_handle_t probe_ch;
static bool probe_ok(const char *stage, esp_err_t err) {
  if(err==ESP_OK) return true;
  Serial.printf("PATO TOUCH ERROR %s %s\n",stage,esp_err_to_name(err));
  return false;
}
static bool touchReady=false;
static bool initTouch() {
  static touch_sensor_sample_config_t sample[] = { TOUCH_SENSOR_V3_DEFAULT_SAMPLE_CONFIG(1,1,1) };
  const touch_sensor_config_t config = TOUCH_SENSOR_DEFAULT_BASIC_CONFIG(1,sample);
  touch_channel_config_t channel = {};
  channel.active_thresh[0]=1000;
  return probe_ok("controller",touch_sensor_new_controller(&config,&probe_ctl)) &&
     probe_ok("channel",touch_sensor_new_channel(probe_ctl,TOUCH_PAD_GPIO2_CHANNEL,&channel,&probe_ch)) &&
     probe_ok("enable",touch_sensor_enable(probe_ctl)) &&
     probe_ok("scan",touch_sensor_start_continuous_scanning(probe_ctl));
}

constexpr int DIN=32, CLK=33, CS=22, DC=23, RST=4;

static bool lcdHardwareSPI=false;
static void byteOut(uint8_t b) {
  if(lcdHardwareSPI){SPI.transfer(b);return;}
  for(uint8_t bit=0x80;bit;bit>>=1){
    digitalWrite(DIN,(b&bit)?HIGH:LOW);
    digitalWrite(CLK,HIGH);
    digitalWrite(CLK,LOW);
  }
}
static void send(uint8_t cmd,const uint8_t* data,size_t n){
  digitalWrite(CS,LOW);
  digitalWrite(DC,LOW);byteOut(cmd);digitalWrite(DC,HIGH);
  for(size_t i=0;i<n;i++)byteOut(data[i]);
  digitalWrite(CS,HIGH);
}
static void one(uint8_t cmd,uint8_t a){send(cmd,&a,1);}
static void bare(uint8_t cmd){send(cmd,nullptr,0);}
static void fill(uint16_t rgb){
  const uint8_t x[]={0,0,0,239},y[]={0,0,1,63};
  send(0x2a,x,4);send(0x2b,y,4);
  digitalWrite(CS,LOW);digitalWrite(DC,LOW);byteOut(0x2c);
  digitalWrite(DC,HIGH);
  uint8_t row[480];
  for(int i=0;i<240;i++){row[i*2]=rgb>>8;row[i*2+1]=rgb;}
  for(int j=0;j<320;j++){SPI.writeBytes(row,sizeof(row));if((j&31)==31) yield();}
  digitalWrite(CS,HIGH);
}
void setup(){
  Serial.begin(115200);
  touchReady=initTouch();
  for(int p : {DIN,CLK,CS,DC,RST})pinMode(p,OUTPUT);
  digitalWrite(CS,HIGH);digitalWrite(CLK,LOW);
  digitalWrite(RST,HIGH);delay(30);digitalWrite(RST,LOW);delay(30);digitalWrite(RST,HIGH);delay(150);
  bare(0x01);delay(150);bare(0x11);delay(150);
  one(0x36,0x00);one(0x3a,0x55);
  const uint8_t porch[]={0x0c,0x0c,0,0x33,0x33};
  send(0xb2,porch,5);
  one(0xb7,0x35);one(0xbb,0x19);one(0xc0,0x2c);
  one(0xc2,1);one(0xc3,0x12);one(0xc4,0x20);one(0xc6,0x0f);
  const uint8_t power[]={0xa4,0xa1};send(0xd0,power,2);
  bare(0x21);bare(0x13);delay(10);bare(0x29);delay(120);
  SPI.begin(CLK,-1,DIN,-1);
  SPI.beginTransaction(SPISettings(8000000,MSBFIRST,SPI_MODE0));
  lcdHardwareSPI=true;
}


constexpr int Top=69, Bottom=166, Left=59, Gap=134, Width=68;
static uint16_t prev[Bottom-Top+1][Width];
static uint16_t rgb(int r,int g,int b){return ((r>>3)<<11)|((g>>2)<<5)|(b>>3);}
static bool oval(int x,int y,int cx,int cy,int rx,int ry){
  int dx=x-cx,dy=y-cy;
  return dx*dx*ry*ry+dy*dy*rx*rx<=rx*rx*ry*ry;
}
static uint16_t eyePixel(int x,int y,int gx,int gy){
  if(!oval(x,y,34,118,32,48)) return 0;
  if(oval(x,y,25+gx,97+gy,8,10))return rgb(231,255,251);
  if(oval(x,y,48+gx,139+gy,4,4))return rgb(143,255,247);
  if(oval(x,y,34+gx,119+gy,20,29))return rgb(20,122,131);
  return rgb(74+(Bottom-y)/5,193+(Bottom-y)/2,203+(Bottom-y)/2);
}

static uint16_t smoothPixel(int x,int y,int sx4,int sy4){
  const int ix=sx4>=0?sx4/4:(sx4-3)/4;
  const int iy=sy4>=0?sy4/4:(sy4-3)/4;
  const int fx=sx4-ix*4,fy=sy4-iy*4;
  const uint16_t a=eyePixel(x,y,ix,iy);
  if(!(fx|fy))return a;
  const uint16_t b=fx?eyePixel(x,y,ix+1,iy):a;
  const uint16_t c=fy?eyePixel(x,y,ix,iy+1):a;
  const uint16_t d=fx&&fy?eyePixel(x,y,ix+1,iy+1):a;
  if(a==b && a==c && a==d)return a;
  const int w0=(4-fx)*(4-fy), w1=fx*(4-fy),w2=(4-fx)*fy,w3=fx*fy;
  const uint32_t rb=((a&0xf81fu)*w0+(b&0xf81fu)*w1+(c&0xf81fu)*w2+(d&0xf81fu)*w3+0x4008u)>>4;
  const uint32_t g=((a&0x07e0u)*w0+(b&0x07e0u)*w1+(c&0x07e0u)*w2+(d&0x07e0u)*w3+0x0100u)>>4;
  return (rb&0xf81fu)|(g&0x07e0u);
}

static void renderFrame(int closed,int gx,int gy){
  const int t=Top+(78*closed+500)/1000;
  const int b=Bottom-(20*closed+500)/1000;
  const int fade=constrain((closed-630)*255/370,0,255);
  for(int v=Top;v<=Bottom;v++){
    uint16_t *line=prev[v-Top];
    int a=Width,z=-1;
    for(int u=0;u<Width;u++){
      uint16_t c=(closed<1000 && v>=t && v<=b)?smoothPixel(u,v,gx,gy):0;
      const int d=abs(u-34);
      if(fade && d<=27){
        int curve=148-(8*d*d+364)/729;
        int k=abs(v-curve);
        int alpha=k<=1?255:(k==2?160:(k==3?56:0));
        alpha=alpha*fade/255;
        if(alpha){
          const int r=((c>>11)&31)*255/31,g=((c>>5)&63)*255/63,bl=(c&31)*255/31;
          c=rgb((r*(255-alpha)+103*alpha)/255,(g*(255-alpha)+227*alpha)/255,(bl*(255-alpha)+213*alpha)/255);
        }
      }
      if(c!=line[u]){if(a==Width)a=u;z=u;line[u]=c;}
    }
    if(z<a)continue;
    const uint8_t cols[]={0,uint8_t(v),0,uint8_t(v)};
    for(int eye=0;eye<2;eye++){
      int lo=Left+eye*Gap+a,hi=Left+eye*Gap+z;
      const uint8_t rows[]={uint8_t(lo>>8),uint8_t(lo),uint8_t(hi>>8),uint8_t(hi)};
      send(0x2a,cols,4);send(0x2b,rows,4);
      digitalWrite(CS,LOW);digitalWrite(DC,LOW);byteOut(0x2c);digitalWrite(DC,HIGH);
      uint8_t buf[Width*2];
      for(int u=a;u<=z;u++){buf[(u-a)*2]=line[u]>>8;buf[(u-a)*2+1]=line[u];}
      SPI.writeBytes(buf,(z-a+1)*2);
      digitalWrite(CS,HIGH);
    }
    if((v&15)==0) yield();
  }
}
static int ease(int t){return t*t*(3000-2*t)/1000000;}
void loop(){
  static bool first=true,touched=false,near=false;
  static int32_t base=2300*256;
  static uint8_t confirm=0,nearConfirm=0,bad=0;
  static uint32_t boot,scan=0,lastLog=0,nextLook,moveStart=0;
  static uint32_t lidStart=0;
  static int closeAmount=0,lidFrom=0,lidTo=0;
  static int x=0,y=0,fromX=0,fromY=0,targetX=0,targetY=0;
  static uint32_t seedSum=0,seedCount=0;
  static int rendered=-1,renderedX=99,renderedY=99;
  static bool glanceOut=false;
  if(first){fill(0);boot=millis();nextLook=boot+3800;randomSeed(micros());first=false;}
  uint32_t now=millis();
  if(touchReady && uint32_t(now-scan)>=20){
    scan=now;
    uint32_t value=0;
    const bool ok=touch_channel_read_data(probe_ch,TOUCH_CHAN_DATA_TYPE_SMOOTH,&value)==ESP_OK && value;
    if(ok){
      bad=0;
      if(now-boot<650){
        if(value>=2050 && value<=2510){seedSum+=value;seedCount++;base=int32_t(seedSum*256/seedCount);}
      }else{
        int32_t delta=int32_t(value)-base/256;
        if(!touched && !near && delta<36 && delta>-400) base+=(int32_t(value)*256-base)/112;
        const bool nearChange=near ? delta<=36 : delta>=60;
        nearConfirm=nearChange?nearConfirm+1:0;
        if(nearConfirm>=3){
          near=!near;nearConfirm=0;
          if(!touched){
            fromX=x;fromY=y;targetX=0;targetY=near?-24:0;moveStart=now;
            glanceOut=false;nextLook=now+3600;
          }
          Serial.println(near?"PATO EXPRESS NEAR":"PATO EXPRESS FAR");
        }
        const bool change=touched ? delta<=115 : delta>=185;
        confirm=change?confirm+1:0;
        if(confirm>=3){
          touched=!touched;confirm=0;lidFrom=closeAmount;lidTo=touched?1000:0;lidStart=now;
          fromX=x;fromY=y;targetX=touched?x:0;targetY=touched?y:(near?-24:0);moveStart=touched?0:now;glanceOut=false;nextLook=now+3100;
          Serial.println(touched?"PATO EXPRESS PRESS":"PATO EXPRESS RELEASE");
        }
      }
      if(now-lastLog>=700){lastLog=now;Serial.printf("PATO SUAVE SPI STATE %s %lu %ld\n",touched?"CLOSED":(near?"NEAR":"OPEN"),(unsigned long)value,(long)(int32_t(value)-base/256));}
    } else {
      confirm=0;nearConfirm=0;if(bad<15)++bad;
      if(bad==15){near=false;} if(bad==15 && touched){touched=false;lidFrom=closeAmount;lidTo=0;lidStart=now;nextLook=now+4000;}
    }
  }
  if(closeAmount!=lidTo){
    const uint32_t duration=lidTo?180:330;
    int p=std::min<uint32_t>(1000u,uint32_t(now-lidStart)*1000u/duration);
    closeAmount=lidFrom+(lidTo-lidFrom)*ease(p)/1000;
  }
  if(!touched && closeAmount==0){
    if(!near && int32_t(now-nextLook)>=0){
      fromX=x;fromY=y;moveStart=now;
      if(!glanceOut){
        targetX=4*(random(2)?1:-1)*int(random(2,5));targetY=4*int(random(-2,3));
        glanceOut=true;nextLook=now+random(800,1650);
        Serial.printf("PATO EXPRESS LOOK %d %d\n",targetX/4,targetY/4);
      }else{
        targetX=0;targetY=0;glanceOut=false;nextLook=now+random(3000,7001);
      }
    }
    if(moveStart){
      int p=std::min<uint32_t>(1000u,uint32_t(now-moveStart)*1000u/125u);
      int q=ease(p);
      const int dx=(targetX-fromX)*q,dy=(targetY-fromY)*q;
      x=fromX+(dx+(dx>=0?500:-500))/1000;
      y=fromY+(dy+(dy>=0?500:-500))/1000;
      if(p==1000)moveStart=0;
    }
  }
  static uint32_t frameDue=0,lastFrame=0;
  constexpr uint32_t FrameIntervalUs=20000;
  uint32_t tick=micros();
  if(!frameDue)frameDue=tick;
  if(int32_t(tick-frameDue)>=0){
    frameDue+=FrameIntervalUs;
    if(int32_t(tick-frameDue)>=0)frameDue=tick+FrameIntervalUs;
    if(closeAmount!=rendered || x!=renderedX || y!=renderedY){
      renderFrame(closeAmount,x,y);
      uint32_t spent=micros()-tick;
      uint32_t gap=lastFrame?tick-lastFrame:0;
      Serial.printf("PATO FRAME %lu %lu\n",(unsigned long)spent,(unsigned long)gap);
      lastFrame=tick;rendered=closeAmount;renderedX=x;renderedY=y;
    }
  }

  delay(1);
}
