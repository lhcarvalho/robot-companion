# Pato | bancada Arduino da Nano

Checkpoint de 2026-12-05. Estes sketches são **independentes**, não substituem o firmware ESP-IDF do robô. Compile e grave um por vez.

- Placa: Waveshare ESP32-P4-NANO-WIFI6-DB (seleção exata de placa no Arduino IDE), Arduino ESP32 3.3.11 e definição/variante da Waveshare. [Instruções da Waveshare](https://docs.waveshare.com/ESP32-P4-NANO-WIFI6-DB/Arduino).
- Bancada alimentada pelo USB-C do computador. Não usar o módulo de 9 V da protoboard junto com a Nano nesse teste.
- Tela Waveshare SPI 2″ 240×320 ST7789V: **VCC 3V3**, GND, DIN GPIO32, CLK GPIO33, CS GPIO22, DC GPIO23, RST GPIO4. BL ficou desconectado e isolado nesta montagem. Confira sinais pelo rótulo, não só pelas cores dos fios. [Manual da tela](https://www.waveshare.com/wiki/2inch_LCD_Module).
- Toque nativo: cobre oculto no verso do plástico de teste → fio curto → resistor de 1 kΩ em série → GPIO2. Deixar a mão longe ao ligar. Uma zona na bancada; três zonas na carcaça futura. [Evidências e pinagem candidata](../../../docs/hardware/pato-native-touch-bench.md).

| Sketch | Estado nesta sessão |
|---|---|
| [pato_lcd_blink_v3](pato_lcd_blink_v3/pato_lcd_blink_v3.ino) | Piscada espontânea e reabertura V3 aprovadas visualmente. Sem toque. |
| [pato_touch_probe](pato_touch_probe/pato_touch_probe.ino) | Três toques foram distinguidos através do plástico de teste; saída serial 115200. |
| [pato_touch_carinho_leve_v2](pato_touch_carinho_leve_v2/pato_touch_carinho_leve_v2.ino) | Fechava ao manter o toque e reabria ao soltar; o ajuste mais sensível também detectou mão próxima. Referência de bancada, não calibração final. |
| [pato_olhar_proximidade](pato_olhar_proximidade/pato_olhar_proximidade.ino) | Forma dos olhos e pálpebras aprovada; duas respostas pela intensidade capacitiva (mão próxima → olhar para cima; sinal forte → fechar enquanto mantido). Cadência visual ainda irregular. |
| [pato_olhar_suave_spi](pato_olhar_suave_spi/pato_olhar_suave_spi.ino) | **Último sketch gravado**. SPI de hardware em 8 MHz após inicialização da tela, atualização parcial e posição fracionária das pupilas. Verificação serial: 18 intervalos ativos de 20 ms; 22 desenhos de 14,0–17,9 ms durante olhadinhas. Ainda falta confirmar a aparência na tela e a fluidez da reabertura. Para voltar ao estado visivelmente aprovado, use pato_olhar_proximidade. |
| [pato_camera_check](pato_camera_check/pato_camera_check.ino) | Câmera OV5647 no conector CAM; captura de quadros RGB565 verificada; logs a 115200. |
| [pato_camera_burst](pato_camera_burst/pato_camera_burst.ino) | Captura de cinco quadros a 921600 bps após comando ASCII b. Foi usado RGB888 a 800×800; código tem fallback RGB565. Captura local sob demanda, sem Wi-Fi; não há fotos no repositório. Qualidade de cor/exposição aguardando teste em luz natural. |

As duas respostas são inferências pela intensidade do sinal, não medições de distância nem garantia de contato. Recalibrar individualmente na carcaça definitiva e verificar falsos acionamentos. Usar apenas a carcaça fechada para um teste com crianças.

## Proposta de chicote da tela (não fabricada)
Manter PH2.0 de 8 vias do lado da tela. Trocar pontas Dupont individuais por um chicote flexível e conector com trava em uma pequena adaptadora junto à Nano; [JST GH](https://www.jst-mfg.com/product/index.php?lang=2&series=105) de 8 vias é candidato. Fixar o chicote na cabeça e no tronco, com alívio de tração e uma curva livre no pescoço. Não fixar comprimento, raio de curva ou pinagem da adaptadora até ensaiar os extremos de pan/tilt e conferir continuidade, folga, interferência e qualidade SPI. O cabo CSI da câmera é separado e ainda precisa de validação própria no pescoço.
