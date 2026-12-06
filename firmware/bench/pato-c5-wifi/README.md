# Banco de Wi-Fi do Pato (ESP32-P4 Nano + ESP32-C5)

Esta imagem de teste é separada dos programas de olhos e voz. Ela só escuta anúncios Wi-Fi e registra a quantidade de redes encontradas, sem identificar as redes, conectar ou armazenar senhas.

## Resultado de bancada, 2026-12-06

- Placa Waveshare ESP32-P4-NANO-WIFI6-DB com P4 rev. 3.2, flash de 16 MB e antena externa conectada.
- Imagem de teste ESP-IDF 6.0.2 (`4879d6d`): conferida antes da gravação; host C5 com SDIO no slot 1. Aplicativo gravado e verificado na partição ativa, sem trocar bootloader, tabela de partições ou firmware do C5.
- A execução registrou `Guru Meditation Error: Core 0 panic'ed (Illegal instruction)` antes de produzir qualquer resultado de varredura. Isso não valida nem descarta a operação do rádio. O aplicativo de voz anterior foi restaurado e a gravação verificada.
- Reteste: compilar com ESP-IDF 5.5.5 para aproximar a base do SDK Arduino instalado. Conservar o ELF do teste para permitir decodificar um eventual erro de inicialização.

A sequência de aceitação é: varredura passiva, conexão com IP, HTTPS e então uma chamada de texto pelo OpenRouter. Nenhuma credencial deve entrar no código, nos logs ou no repositório.
