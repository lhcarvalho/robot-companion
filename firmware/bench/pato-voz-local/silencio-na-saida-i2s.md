# Silêncio quando falta áudio novo na conversa do Pato

Regressão relatada no primeiro teste falado: a voz saiu robotizada, com impressão de eco. O teste de voz isolado usava o driver Arduino com limpeza automática do buffer de saída; a versão de conversa usa ESP-IDF 5.5.5, cujo padrão é deixar essa limpeza desativada. Se o sintetizador não abastecer o buffer a tempo, o I²S pode repetir amostras antigas. É uma causa provável, não ainda confirmada pelo reteste acústico.

Na inicialização de áudio da conversa, a mudança equivalente no fonte é:

```c
i2s_chan_config_t ch = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
ch.auto_clear_after_cb = true;  // Envia silêncio quando não há novas amostras.
TRY(i2s_new_channel(&ch, &tx, &rx));
```

A imagem privada de bancada foi relinkada mantendo o sintetizador, o perfil aprovado e os demais componentes. Foi inspecionada para confirmar que apenas a inicialização do I²S do Pato passa a ativar a limpeza de TX, sem mudar o caminho de RX. Tamanho 3.249.040 bytes, dentro de `app0`. Não publicar o binário integrado ou credenciais no Git.

- [Configuração usada no Arduino ESP32](https://github.com/espressif/arduino-esp32/blob/3.3.11/libraries/ESP_I2S/src/ESP_I2S.cpp)
- [Comportamento de auto-clear no ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32p4/api-reference/peripherals/i2s.html)
