#include <Arduino.h>
#include <Wire.h>
#include <driver/i2c_master.h>
#include <ESP_Video.h>

// Standalone bench test: diagnostic text only; no display, Wi-Fi or stored images.
static ESPVideoClass video;
static ESPVideoCaptureDevClass capture;
static i2c_master_bus_handle_t bus = nullptr;
static bool ready = false;
static unsigned long frames = 0;

void setup() {
  Serial.begin(115200);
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
  if (!capture.setFormat(ESP_VIDEO_FORMAT_RGB565)) {
    Serial.println("CSI_FAIL RGB565");
    return;
  }
  if (!capture.startCapture()) {
    Serial.println("CSI_FAIL start capture");
    return;
  }
  ready = true;
  Serial.println("CSI_START");
}

void loop() {
  if (!ready) { delay(1000); return; }
  bool invalid = false;
  {
    ESPVideoBufferClass frame = capture.captureBuffer();
    invalid = !frame.valid() || frame.size() == 0 ||
              frame.getWidth() == 0 || frame.getHeight() == 0;
    if (!invalid) {
      ++frames;
      if (frames <= 5 || frames % 60 == 0) {
        Serial.printf("CSI_FRAME %lu %lux%lu %lu bytes %s\n",
            frames, (unsigned long)frame.getWidth(), (unsigned long)frame.getHeight(),
            (unsigned long)frame.size(), frame.formatName());
      }
    }
  }
  if (invalid) { Serial.println("CSI_FAIL invalid frame"); delay(200); }
}