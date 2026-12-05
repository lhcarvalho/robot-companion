# Pato V05 | Toque capacitivo nativo

**Decisão de 2026-12-05:** manter **uma zona ativa na bancada**. A carcaça do Pato terá **três zonas independentes**: topo da cabeça, bochecha esquerda e bochecha direita. Não usar TTP223B/TTP224.

| Zona | GPIO | Estado |
|---|---:|---|
| Topo | GPIO2 | Canal verificado com um eletrodo de teste; integração no topo da carcaça pendente |
| Bochecha esquerda | GPIO3 | Candidato, ainda não testado |
| Bochecha direita | GPIO5 | Candidato, ainda não testado |

Aplica-se à **Waveshare ESP32-P4-NANO-WIFI6-DB**, não à Dev Kit anterior. GPIO4 permanece como reset da tela Waveshare 2″ SPI ST7789V. GPIO6 está ligado ao ESP32-C5 e GPIO7/GPIO8 são compartilhados no barramento da câmera e outros periféricos. Não reaproveitá-los para toque. Conferir o [mapa da Waveshare](https://docs.waveshare.com/ESP32-P4-NANO-WIFI6-DB#gpio-allocation).

## Evidência de bancada

- Nano alimentada pelo USB-C do notebook. Um pedaço de fita de cobre atrás de plástico de teste, com contato direto ao fio, resistor de **1 kΩ em série** e GPIO2. O dedo encosta na face externa do plástico, sem contato elétrico com o cobre. Cada zona terá seu próprio eletrodo, fio e resistor perto da placa.
- Diagnóstico local Arduino ESP32 3.3.11 usando o driver nativo de toque do P4 (GPIO2, canal 1). A piscada aprovada permaneceu ativa, sem reação ao toque nesta versão.
- Na série registrada a 10 amostras/s, o repouso inicial ficou em **2261–2267** contagens. Três contatos intencionais por aproximadamente 2 s produziram picos distintos de **2963, 3017 e 3069** contagens. O sinal recuou em cada soltura. Valores brutos de diagnóstico, **não** limiares para a carcaça final.
- A validação cobre um eletrodo no plástico de bancada. Não comprova a sensibilidade em material/espessura finais nem o uso simultâneo das três zonas, câmera, Wi-Fi, áudio e servos.

## Próxima validação

Fixar as três áreas na face interna da casca definitiva, sem folga de ar, com fios curtos e afastados de motores e outros sinais ruidosos. Medir repouso, toque e soltura separadamente por zona; testar toques vizinhos/simultâneos, falsos disparos e acionamento com a eletrônica ligada. Só então fixar dimensões, limiares e roteamento. Referência: [guia de toque da Espressif](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32p4/schematic-checklist-esp32p4.html#touch-sensor).
