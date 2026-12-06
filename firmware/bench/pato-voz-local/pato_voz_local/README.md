# Bancada isolada: voz local do Pato

O ESP32-P4 sintetiza um texto UTF-8 com eSpeak NG pt-BR, converte o PCM para 48 kHz e o toca no ES8311 da Nano. Não usa Wi-Fi, microfone nem clipe pré-gravado. Choque de requisitos: este é um teste isolado, não o firmware integrado de conversa. Preservar a imagem aprovada e restaurá-la depois do teste. Não alterar bootloader ou partições.

Na USB serial a 115200, envie `p` mais fim de linha para a frase de referência, ou `f texto` mais fim de linha para sintetizar texto novo. A serial só reporta resultado, quantidade de amostras e tempo até primeiro envio I²S; não registra o texto. Começar com o alto-falante afastado do ouvido. A qualidade e a audibilidade dependem de confirmação presencial.

Placa: `esp32:esp32:waveshare_esp32_p4_nano_wifi6_db` (Arduino ESP32 3.3.11). Compilar com as seguintes cópias locais, passadas com `--library`:
- `pschatzmann/arduino-espeak-ng` d0186c9523ff094ed7b99bd8b38529871dd0a991
- `pschatzmann/arduino-posix-fs` d6ad4dfd01d8028d9c78fdbeb6b7bd1b206f2754
- `pschatzmann/arduino-audio-tools` 5d3fcbd9c5d80104ce4ae0f58c5b497251a9be37

Código de bancada sob GPL-3.0-or-later por ligação com eSpeak NG. As dependências não são vendorizadas nesta branch. Não integrar ao firmware aprovado sem avaliar a licença e o impacto no uso simultâneo de voz, toque e olhos.

A compilação para a Waveshare 3.3.11 informou 1.613.048 bytes de programa. Na Nano, eSpeak iniciou com voz pt-BR a 22.050 Hz. No primeiro teste registrou-se PCM enviado ao I²S e a imagem de conversa foi restaurada; Luiz estava longe e não confirmou som. Depois, com autorização, o piloto foi carregado novamente. Uma repetição registrou 182.110 amostras PCM a 48 kHz (cerca de 3,79 s), com primeiro envio ao I²S em 7 ms após iniciar a síntese (não é latência acústica medida). A audibilidade e a naturalidade continuam pendentes. O piloto ficou ativo por solicitação de Luiz; não restaurar a conversa até ele confirmar que ouviu ou pedir explicitamente a restauração.

Luiz descreveu a tentativa com ganho de 141% como muito distorcida. A imagem anterior de voz foi restaurada e verificada, sem carregar o firmware de conversa. Em seguida, foi instalada a revisão de ajuste em tempo real já solicitada por Luiz. Sem reproduzir áudio, foi confirmada pela serial a base `timbre=0 gain=100 rate=150 pitch=53 range=50 gap=0 volume=90`. A revisão atual carrega 141% inicialmente, mas não toca no boot: após reiniciar, usar `c gain 100` e confirmar com `s` antes de tocar até atualizar o padrão. Para comparar um fator de cada vez, usar `c timbre 0|1|2`, `c gain`, `c rate`, `c pitch`, `c range`, `c gap` ou `c volume`, seguidos de um valor, e conferir com `s`; os atalhos `0|1|2` mudam múltiplos parâmetros e não servem para comparação controlada. O novo teste de áudio aguarda Luiz estar perto da Nano.
