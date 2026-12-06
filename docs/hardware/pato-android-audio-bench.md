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
