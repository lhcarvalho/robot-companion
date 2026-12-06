# Bancada isolada: voz local do Pato

O ESP32-P4 sintetiza um texto UTF-8 com eSpeak NG pt-BR, converte o PCM para 48 kHz e o toca no ES8311 da Nano. Não usa Wi-Fi, microfone nem clipe pré-gravado. Choque de requisitos: este é um teste isolado, não o firmware integrado de conversa. Preservar a imagem aprovada e restaurá-la depois do teste. Não alterar bootloader ou partições.

Na USB serial a 115200, envie `p` mais fim de linha para a frase de referência, ou `f texto` mais fim de linha para sintetizar texto novo. A serial só reporta resultado, quantidade de amostras e tempo até primeiro envio I²S; não registra o texto. Começar com o alto-falante afastado do ouvido. A qualidade e a audibilidade dependem de confirmação presencial.

Placa: `esp32:esp32:waveshare_esp32_p4_nano_wifi6_db` (Arduino ESP32 3.3.11). Compilar com as seguintes cópias locais, passadas com `--library`:
- `pschatzmann/arduino-espeak-ng` d0186c9523ff094ed7b99bd8b38529871dd0a991
- `pschatzmann/arduino-posix-fs` d6ad4dfd01d8028d9c78fdbeb6b7bd1b206f2754
- `pschatzmann/arduino-audio-tools` 5d3fcbd9c5d80104ce4ae0f58c5b497251a9be37

Código de bancada sob GPL-3.0-or-later por ligação com eSpeak NG. As dependências não são vendorizadas nesta branch. Não integrar ao firmware aprovado sem avaliar a licença e o impacto no uso simultâneo de voz, toque e olhos.
