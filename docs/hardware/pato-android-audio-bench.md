# Pato Nano: bancada de áudio pelo Android

Checkpoint 2026-12-06. O Android detectou o adaptador CH343 (`1a86:55d3`) e leu mensagens `PATO SUAVE SPI` a 115200 8N1. O dono conectou o alto-falante do kit. Ainda não houve gravação pelo Android, leitura de partições da unidade ou teste físico de áudio.

Foram compilados para `esp32:esp32:waveshare_esp32_p4_nano_wifi6_db` com Arduino ESP32 3.3.11 e definição oficial Waveshare:

| Arquivo de aplicação | Origem | Bytes | SHA-256 |
|---|---|---:|---|
| `Pato-teste-audio-0x10000.bin` | [Exemplo i2s da Waveshare](https://github.com/waveshareteam/ESP32-P4-NANO-WIFI6-DB/tree/main/examples/Arduino/i2s), sem alterações | 396448 | `c403e0e137768aa45b6eccfb3817b540792a841c4c0e5887bc3ef874ee1b10c5` |
| `Pato-restaurar-olhos-0x10000.bin` | [pato_olhar_suave_spi](https://github.com/lhcarvalho/robot-companion/blob/debce9578b136e9da50a7aff3a53c8629c8ca55a/firmware/bench/pato-nano/pato_olhar_suave_spi/pato_olhar_suave_spi.ino) | 348208 | `46d63b87538bdf2ed21cc9e254fa9fed201bd0d6dd2d7fb244e5e5e6d115766a` |

O esptool 5.3.1 validou os cabeçalhos, checksums e hashes de ambos. A tabela de partições e o bootloader **gerados nas duas compilações** são idênticos, com app0 em `0x10000`. A tabela da placa física ainda precisa ser checada antes da gravação de aplicação isolada. Não usar Erase Flash nem alterar eFuses. Arquivos binários disponibilizados ao proprietário separadamente. O código da placa ainda é o dos olhos. O próximo teste é identificar a unidade no gravador, preferir backup antes de escrever, e confirmar retorno de voz e restauração da animação.

## Leitura no gravador Android

O ESP Flasher v0.1.0 identificou ESP32-P4 rev. 3.2 e flash de 16 MB, mas mostrou `Flash encryption: Yes`. Uma leitura de 4096 bytes a partir de `0x8000` começou com o identificador de entrada ESP-IDF (`0x50AA`), mas não continha uma segunda entrada válida nem checksum de tabela verificável. Isso não confirma criptografia nem mapa de gravação. Não gravar, apagar ou alterar eFuses. Quando houver acesso ao notebook, confirmar com `esptool --chip esp32p4 --port <porta> get-security-info` e repetir a leitura da tabela com ferramenta oficial. Não houve escrita na placa nesta etapa.

O proprietário desconectou o gravador e confirmou que os olhos voltaram na tela após RESET. O teste de áudio aguarda o notebook; não foi gravado firmware pelo Android.

## Verificação oficial pelo notebook

Espressif esptool v5.3.1, conexão USB COM5, confirmou ESP32-P4 rev. 3.2, Secure Boot e Flash Encryption desativados e SPI_BOOT_CRYPT_CNT = 0. Isso contradiz a indicação do aplicativo Android. A leitura oficial da tabela em `0x8000` validou MD5 e confirmou `app0` em `0x10000`, tamanho `0x640000`. Backup local de 512 KiB do início de `app0` contém imagem íntegra (checksum e hash validados pelo esptool), SHA-256 `f04fb56cdf24224ca01a38f26677db929046af34743253c06f6cbffb1bc8d7d2`. Nenhum dado de NVS ou firmware completo foi publicado. Sem gravação na placa até o momento. Preferir a ferramenta oficial para escrever o teste.

## Teste de áudio gravado pelo Windows

2026-12-06 16:33 UTC: o proprietário escolheu gravar pelo notebook. Compilado localmente o exemplo `examples/Arduino/i2s` extraído da Waveshare, com a variante Nano e Arduino ESP32 3.3.11. A tabela de partições do build bateu byte a byte com a leitura oficial da placa na extensão da tabela gerada. O esptool gravou apenas a aplicação em `0x10000`, verificou o hash e reiniciou. O backup verificado dos olhos não foi modificado. Esta compilação Windows substitui a imagem de áudio compilada na nuvem para fins de rastreabilidade.

- SHA-256 do aplicativo Windows gravado: `603e4c57ab19289c573985fc973e8ad13fcb3cc9472aeeb4ab3de55e23134fb9` (396464 bytes).
- SHA-256 das fontes no notebook: `i2s.ino` = `f7fa04795d98d8878fd0d6db9c11f49e25227e4701ba78941948c18b9df352ca`; `ES8311.h` = `41f4944d53967b4e3ba0083cac70c2a553c0e4aa4b89a98ff4e550a12082eb68`; `ES8311.cpp` = `afce43e0366979ec274b8c4b7152d3404c84d2772caca3c625c78dd0490d654d`. [Exemplo oficial](https://github.com/waveshareteam/ESP32-P4-NANO-WIFI6-DB/tree/8f056ea26513eb1ffa868f190d5f17fd4251665f/examples/Arduino/i2s).
- Serial confirmou `ES8311 ready`, 48 kHz mono de 16 bits e picos de entrada 289, 299 e 333. Só os níveis foram lidos, não o áudio. Reprodução audível ainda não confirmada pelo proprietário. Tela e toque não integram o loopback; os olhos não foram restaurados nesta etapa.

Luiz confirmou que ouviu a própria voz no alto-falante após notar chiado baixo. Loopback audível confirmado, qualidade ruim na bancada. Não foi gravado outro programa. Próximo teste sugerido: reprodução de uma frase de referência sem realimentação do microfone, para avaliar primeiro a saída.

## Primeira frase do Pato

2026-12-06 16:38 UTC: versão de [reprodução local](../../firmware/bench/pato-nano/pato_frase_teste/README.md) gravada em `app0`, hash verificado. Arquivo de aplicação SHA-256 `6ec1873541157307122f312e08a0d5c4ebfc0cf452cbd35082242f8c1e428316`; WAV sintetizado localmente com Microsoft Maria Desktop pt-BR, 48 kHz e 143145 amostras, SHA-256 `e7b79b4c5676a48c601732f16adfbec152a7e9910486e8c0b7b5a0ad350139b4`. Limite de pico PCM 14000. O log `PATO FRASE OK 286290 bytes` confirmou a escrita digital; Luiz ouviu a frase e a descreveu como baixa. O teste não lê o microfone nem usa rede. Antes de gravar a imagem maior foi preservada, no notebook, a cauda do aplicativo original de `0x90000` a `0xC0000` exclusivo (SHA-256 `5b11c797bf0bcf119479cf247e29de03051962c2bd96606713e8ece072a413ad`), além do backup original de 512 KiB. Não houve restauração dos olhos nesta etapa.

2026-12-06 16:40 UTC: variante de [volume ajustável](../../firmware/bench/pato-nano/pato_frase_volume_teste/README.md) gravada e verificada em `app0`, SHA-256 `3f010a8c9e083f27cdc465130156fa2ee9e6bbee666865139306b5a054fae42d` (683632 bytes). Mesma amostra PCM da frase inicial. Nível 2 (+3 dB) no boot foi ouvido e descrito como melhor, ainda baixo. Nível 3 (+6 dB) selecionado via serial e nova reprodução confirmada no log, audição e distorção ainda não confirmadas. RESET retorna ao nível 2. Firmware dos olhos continua no backup.

O proprietário ouviu a reprodução do nível 3 e aprovou para o piloto. Geração da amostra no Windows é uma etapa de preparação; execução, controle de ganho e reprodução ocorrem na Nano sem internet e sem captação de microfone. O nível 3 foi aplicado em tempo de execução. O firmware ainda inicia no nível 2 e o backup dos olhos permanece preservado.
