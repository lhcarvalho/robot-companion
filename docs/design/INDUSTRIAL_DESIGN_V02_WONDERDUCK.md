# Robot Companion — adaptação visual WonderDuck (V04)

Status: estudo de forma e montagem modular, não desenho de fabricação. A referência é a [cabeça frontal do WonderDuck](https://www.hiwonder.com/products/wonderduck) e sua [separação entre carcaça e pescoço de dois eixos](https://github.com/Hiwonder/wonderduck_hardware). Não foram incorporados STL nem eletrônica do fabricante. Mantém-se a referência original e a V03 como histórico.

## O que muda

- Cabeça mais arredondada, com máscara escura recuada, lente frontal centralizada na faixa superior e um ressalto inferior ocre fixo. O ressalto sugere o bico sem acrescentar junta, abertura ou servo.
- A câmera acompanha a cabeça, acima da tela e na linha média, com eixo **19 mm abaixo do topo**. O centro da tela fica **54 mm abaixo do topo**. Mantêm-se a câmera OV5647 do kit (revisão e posição real da lente a conferir), a tela SPI de 2″ comprada e o toque capacitivo nativo oculto no topo. O WonderDuck usa outra câmera; sua placa não é nossa referência dimensional.
- Em projeção frontal, assumindo placa de câmera de 32 × 32 mm centrada na lente, LCD de 58 × 35 mm centrado na área ativa, e uma cabeça de 100 × 88 mm, sobram 3 mm acima da placa de câmera e 1,5 mm entre placas. **Não é folga de montagem.** Confrontar com [desenho da tela](https://files.waveshare.com/upload/6/6d/2inch_LCD_Module_2D_Drawing.pdf), lente real, suporte, foco, conectores e folga de cabo antes de cortar. Área ativa 40,8 × 30,6 mm, independente da máscara.

## O que não muda

- **Cabeça e base separáveis:** o módulo superior mantém dois Feetech HD-1910-C001 para girar e inclinar. O P4 fica na parte fixa do núcleo, abaixo da cabeça que se move. A bateria fica na base. Encaixe mecânico com trava e cabo manual com conector polarizado, sem troca energizada. A linha e a vista afastada no CAD representam a separação, não uma trava/conector dimensionados.
- **Primeira versão com movimento:** mantém pan/tilt e a base móvel diferencial planejada, com duas rodas motorizadas e apoio traseiro passivo. A mesma cabeça aceita a base fixa. Ensaiar na bancada antes de rodar no chão; não altera a seleção de motores, a alimentação, os limites mecânicos nem as proteções locais existentes.
- Altura-alvo montada 150 mm, distribuída em 88 mm de cabeça, 18 mm de região de pescoço/interface e 44 mm de base externa. São volumes de referência. Não representa espaço útil, apoio do eixo oposto, autonomia, capacidade da trava, viabilidade da montagem ou passagem da FFC. A folga e o raio do cabo CSI devem ser verificados em todo o curso, além do chicote da tela, antes de fechar o cabeçote.

[SCAD](../../mechanics/cad/industrial_reference_core_mobile_v04.scad) · [PNG](../../mechanics/exports/industrial_reference_core_mobile_v04.png) · [STL](../../mechanics/exports/industrial_reference_core_mobile_v04.stl) · [GLB](../../mechanics/exports/industrial_reference_core_mobile_v04.glb). O STL/GLB é só geometria; pode ser usado como referência no BenchTwin, mas não inclui circuito, juntas nem simulação WonderRL. Use `base_variant="desk"` para prévia da base fixa e `exploded=true` para mostrar a separação.
