#include <Arduino.h>
#include <esp_heap_caps.h>
#include <cstring>
#include <Wire.h>
#include <driver/i2c_master.h>
#include <ESP_Video.h>

// Standalone bench test: diagnostic text only; no display, Wi-Fi or stored images.
static ESPVideoClass video;
static ESPVideoCaptureDevClass capture;
static i2c_master_bus_handle_t bus = nullptr;
static bool ready = false;
static bool rgb888 = false;

void setup() {
  Serial.begin(921600);
  delay(1000);
  Serial.println("Pato CSI check");
  if (!Wire1.begin(SDA, SCL, BOARD_I2C_FREQUENCY_HZ)) {
    Serial.println("CSI_FAIL Wire1");
    return;
  }
  esp_err_t err = i2c_master_get_bus_handle(static_cast<i2c_port_num_t>(BOARD_I2C_PORT), &bus);
  if (err != ESP_OK || bus == nullptr) {
    Serial.printf("CSI_FAIL I2C bus: %s\n", esp_err_to_name(err));
    return;
  }
  ESPVideoCamConfigClass sensorConfig;
  if (!sensorConfig.begin(bus, BOARD_I2C_FREQUENCY_HZ)) {
    Serial.println("CSI_FAIL SCCB setup");
    return;
  }
  ESPVideoCSIConfigClass csiConfig;
  if (!csiConfig.begin(sensorConfig) || !video.begin(csiConfig)) {
    Serial.println("CSI_FAIL video sensor init");
    return;
  }
  if (!capture.begin(ESP_VIDEO_MIPI_CSI_DEVICE_NAME, 2)) {
    Serial.println("CSI_FAIL open capture");
    return;
  }
  rgb888=capture.setFormat(ESP_VIDEO_FORMAT_RGB888);
  if (!rgb888 && !capture.setFormat(ESP_VIDEO_FORMAT_RGB565)) {
    Serial.println("CSI_FAIL RGB565");
    return;
  }
  if (!capture.startCapture()) {
    Serial.println("CSI_FAIL start capture");
    return;
  }
  ready = true;
  Serial.println("PATO READY");
}


void loop() {
  if (!ready) { delay(1000); return; }
  bool trigger=false;
  while (Serial.available()) if (Serial.read()=='b') trigger=true;
  if (!trigger) { delay(10); return; }
  constexpr unsigned n=5;
  constexpr unsigned w=800,h=800;
  const size_t bytes=w*h*(rgb888 ? 3 : 2);
  uint8_t* burst=(uint8_t*)heap_caps_malloc(bytes*n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(!burst){Serial.println("PATO FAIL allocation");return;}
  for(unsigned i=0;i<n;++i) {
    if (i) delay(650);
    bool good=true;
    for(unsigned j=0;j<3;++j){
      ESPVideoBufferClass drop=capture.captureBuffer();
      if(!drop.valid()){good=false;break;}
    }
    {
      ESPVideoBufferClass frame=capture.captureBuffer();
      if(!good||!frame.valid()||!frame.data()||frame.getWidth()!=w||
         frame.getHeight()!=h||frame.size()!=bytes){
        heap_caps_free(burst);Serial.println("PATO FAIL incorrect frame");return;
      }
      memcpy(burst+bytes*i,frame.data(),bytes);
    }
  }
  Serial.printf("PATO BURST %u\n",n);
  for(unsigned i=0;i<n;++i){
    const uint8_t* p=burst+bytes*i;
    uint32_t sum=0;
    for(size_t j=0;j<bytes;++j) sum+=p[j];
    Serial.printf("PATO FRAME %u %u %u %s %lu\n",i+1,w,h,rgb888?"RGB888":"RGB565",(unsigned long)bytes);
    for(size_t j=0;j<bytes;j+=4096){
      const size_t len=(bytes-j<4096)?bytes-j:4096;
      if(Serial.write(p+j,len)!=len){heap_caps_free(burst);return;}
    }
    Serial.printf("PATO END %lu\n",(unsigned long)sum);
  }
  heap_caps_free(burst);
}