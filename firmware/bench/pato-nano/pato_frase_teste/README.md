# Pato: reprodução de uma frase local

Teste separado da tela e do microfone. Reproduz “Oi, eu sou o Pato!” uma vez ao iniciar, com repetição pela letra p na serial a 115200 baud. Não lê microfone, não usa rede, nem faz reconhecimento.

1. Copie `ES8311.h` e `ES8311.cpp` do [exemplo oficial Waveshare fixado](https://github.com/waveshareteam/ESP32-P4-NANO-WIFI6-DB/tree/8f056ea26513eb1ffa868f190d5f17fd4251665f/examples/Arduino/i2s) para esta pasta.
2. No Windows com a voz pt-BR Microsoft Maria Desktop instalada, execute `./gerar-frase.ps1 -OutputDir .` nesta pasta para gerar o cabeçalho PCM e o WAV. Com outra voz instalada, escolha explicitamente a voz e registre a mudança. O WAV e o cabeçalho gerado não são versionados.
3. Compile para `esp32:esp32:waveshare_esp32_p4_nano_wifi6_db`, Arduino ESP32 3.3.11, com o alto-falante do kit no conector dedicado. O log `PATO FRASE OK` confirma a entrega digital, não a audição física.
