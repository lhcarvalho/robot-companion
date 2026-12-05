#include <Arduino.h>

#include <driver/touch_sens.h>
#include <soc/touch_sensor_channel.h>
static touch_sensor_handle_t probe_ctl;
static touch_channel_handle_t probe_ch;
static bool probe_ok(const char *stage, esp_err_t err) {
  if(err==ESP_OK) return true;
  Serial.printf("PATO TOUCH ERROR %s %s\n",stage,esp_err_to_name(err));
  return false;
}
static void probe_run(void *) {
  static touch_sensor_sample_config_t sample[] = {
    TOUCH_SENSOR_V3_DEFAULT_SAMPLE_CONFIG(1, 1, 1)
  };
  const touch_sensor_config_t config = TOUCH_SENSOR_DEFAULT_BASIC_CONFIG(1, sample);
  touch_channel_config_t channel = {};
  channel.active_thresh[0] = 1000;  // diagnostic uses raw reading, not hardware events
  if(probe_ok("controller",touch_sensor_new_controller(&config,&probe_ctl)) &&
     probe_ok("channel",touch_sensor_new_channel(probe_ctl,TOUCH_PAD_GPIO2_CHANNEL,&channel,&probe_ch)) &&
     probe_ok("enable",touch_sensor_enable(probe_ctl)) &&
     probe_ok("scan",touch_sensor_start_continuous_scanning(probe_ctl))) {
    Serial.println("PATO TOUCH READY GPIO2");
    for(;;) {
      uint32_t value=0;
      if(probe_ok("read",touch_channel_read_data(probe_ch,TOUCH_CHAN_DATA_TYPE_SMOOTH,&value)))
        Serial.printf("PATO TOUCH %lu %lu\n",(unsigned long)millis(),(unsigned long)value);
      vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
  vTaskDelete(nullptr);
}

constexpr int DIN=32, CLK=33, CS=22, DC=23, RST=4;
static void byteOut(uint8_t b) {
  for (uint8_t bit=0x80;bit;bit>>=1) {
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
  for(int j=0;j<320;j++) {
    for(int i=0;i<240;i++){byteOut(rgb>>8);byteOut(rgb);}
    if((j&31)==31) yield();
  }
  digitalWrite(CS,HIGH);
}
void setup(){
  Serial.begin(115200);
  if(xTaskCreate(probe_run,"pato_touch",4096,nullptr,1,nullptr)!=pdPASS) Serial.println("PATO TOUCH ERROR task");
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
}

constexpr int Top=69, Bottom=166, Left=59, Gap=134, Width=68;
static uint16_t rgb(int r,int g,int b){return ((r>>3)<<11)|((g>>2)<<5)|(b>>3);}
static bool oval(int x,int y,int cx,int cy,int rx,int ry){
  int x1=x-cx,y1=y-cy;
  return x1*x1*ry*ry+y1*y1*rx*rx<=rx*rx*ry*ry;
}
static uint16_t pixel(int u,int v){
  if(!oval(u,v,34,118,32,48))return 0;
  if(oval(u,v,25,97,8,10))return rgb(231,255,251);
  if(oval(u,v,48,139,4,4))return rgb(143,255,247);
  if(oval(u,v,34,119,20,29))return rgb(20,122,131);
  return rgb(74+(Bottom-v)/5,193+(Bottom-v)/2,203+(Bottom-v)/2);
}
static void dataRow(int v, int visTop, int visBottom){
  uint16_t eyeRow[Width];
  for(int u=0;u<Width;u++)eyeRow[u]=(v>=visTop && v<=visBottom)?pixel(u,v):0;
  // In landscape, a visual horizontal line follows the native page axis.
  const uint8_t cols[]={0,uint8_t(v),0,uint8_t(v)};
  for(int eye=0;eye<2;eye++){
    const int y0=Left+eye*Gap,y1=y0+Width-1;
    const uint8_t rows[]={uint8_t(y0>>8),uint8_t(y0),uint8_t(y1>>8),uint8_t(y1)};
    send(0x2a,cols,4);send(0x2b,rows,4);
    digitalWrite(CS,LOW);digitalWrite(DC,LOW);byteOut(0x2c);digitalWrite(DC,HIGH);
    for(uint16_t c:eyeRow){byteOut(c>>8);byteOut(c);}
    digitalWrite(CS,HIGH);
  }
}
static void lid(int t,int b,bool redraw=true){
  static int oldT=1,oldB=0;
  for(int v=Top;v<=Bottom;v++){
    bool was=v>=oldT && v<=oldB, now=v>=t && v<=b;
    if(redraw && was!=now)dataRow(v,t,b);
  }
  oldT=t;oldB=b;
}
void loop(){
  static bool first=true;
  if(first){fill(0);first=false;randomSeed(micros());}
  lid(Top,Bottom);Serial.println("PATO BLINK V2 OPEN");
  delay(random(2600,5200));
  const int upper[]={75,88,106,126,143,151};
  const int lower[]={166,165,163,160,156,150};
  for(int i=0;i<6;i++){lid(upper[i],lower[i]);delay(8);}
  Serial.println("PATO BLINK V2 CLOSED");
  delay(55);
  // Grow from the closed seam so no detached strip flashes ahead of the lid.
  const uint32_t begun=micros();
  int t=151,b=150;
  uint32_t last=0;
  for(int n=1;n<=98;n++){
    const int nextTop=151-(82*n+49)/98;
    const int nextBottom=150+(16*n+49)/98;
    while(t>nextTop){--t;dataRow(t,Top,Bottom);}
    while(b<nextBottom){++b;dataRow(b,Top,Bottom);}
    const uint32_t due=165000u*n/98u;
    const uint32_t elapsed=micros()-begun;
    if(due>elapsed)delayMicroseconds(due-elapsed);
    if ((n&15)==0) yield();
  }
  last=micros()-begun;
  lid(Top,Bottom,false); // Synchronize dirty-row bookkeeping for the next close.
  Serial.printf("PATO BLINK V3 REOPEN %lu ms\n",(unsigned long)(last/1000));
}

