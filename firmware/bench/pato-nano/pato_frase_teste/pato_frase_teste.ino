// Pato: teste do alto-falante, sem captação de microfone.
#include <Arduino.h>
#include <ESP_I2S.h>
#include <Wire.h>
#include "ES8311.h"
#include "frase_pcm.h"

constexpr uint32_t sampleRate = 48000;
static I2SClass i2s;
static ES8311 codec;
static bool ready = false;
static uint32_t lastPlayed = 0;
static const int16_t tailSilence[480] = {};

static void playPhrase() {
  digitalWrite(PA_POWER, HIGH);
  delay(20);
  const size_t total = sizeof(frase_pcm);
  const auto *audio = reinterpret_cast<const uint8_t *>(frase_pcm);
  size_t done = 0;
  while (done < total) {
    const size_t chunk = min(size_t(1024), total - done);
    const size_t n = i2s.write(audio + done, chunk);
    if (n != chunk) {
      Serial.printf("PATO FRASE ERRO %u/%u bytes\n", unsigned(done + n), unsigned(total));
      digitalWrite(PA_POWER, LOW);
      lastPlayed = millis();
      return;
    }
    done += n;
  }
  for (int i = 0; i < 12; ++i) {
    i2s.write(reinterpret_cast<const uint8_t *>(tailSilence), sizeof(tailSilence));
  }
  delay(25);
  digitalWrite(PA_POWER, LOW);
  Serial.printf("PATO FRASE OK %u bytes\n", unsigned(done));
  lastPlayed = millis();
}

void setup() {
  Serial.begin(115200);
  pinMode(PA_POWER, OUTPUT);
  digitalWrite(PA_POWER, LOW);
  i2s.setPins(I2S_BCLK, I2S_LRCLK, I2S_DOUT, -1, I2S_MCLK);
  if (!Wire1.begin(SDA, SCL, 400000) ||
      !i2s.begin(I2S_MODE_STD, sampleRate, I2S_DATA_BIT_WIDTH_16BIT,
                 I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT) ||
      !codec.initialize(Wire1, PA_POWER, sampleRate)) {
    digitalWrite(PA_POWER, LOW);
    Serial.println("PATO AUDIO INIT ERRO");
    return;
  }
  ready = true;
  digitalWrite(PA_POWER, LOW);
  Serial.println("PATO FRASE READY (p = repetir; microfone nao lido)");
  delay(1200);
  playPhrase();
}

void loop() {
  if (ready && Serial.available() && Serial.read() == 'p' && millis() - lastPlayed > 600) {
    playPhrase();
  }
  delay(10);
}
