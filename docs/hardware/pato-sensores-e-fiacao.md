# Pato V05: proposta de posição dos sensores e fiação

Estas pranchas registram a proposta de montagem, não uma revisão de CAD aprovada, pinagem de fabricação ou confirmação de encaixe.

- [Prancha 1 · Posições dos sensores](../diagrams/pato-1-posicao-dos-sensores.svg)
- [Prancha 2 · Mapa da fiação](../diagrams/pato-2-mapa-da-fiacao.svg)

**Bancada:** um eletrodo foi testado. Topo e duas bochechas são as três zonas previstas, com fios separados que permanecem na cabeça. Veja o [registro de toque nativo](pato-native-touch-bench.md).

**Base proposta:** três VL53L0X voltados para obstáculos via multiplexador I²C; dois TCRT5000 voltados ao chão à frente das rodas; MPU6050 fixo no chassi; encoders das rodas e, como proposta, quatro microswitches no para-choque. A lógica de parada fica na base. A posição, cobertura, corrente, pinos e mecanismo de encaixe ainda precisam ser testados. Não operar perto de bordas sem validação. A fiação de cada sensor fica no próprio módulo; o plugue une alimentação regulada e comunicação, sem sustentar a carga mecânica e sem troca energizada.

As funções de FSR50N, reeds e NTCs são candidatas, não exigências do primeiro teste. Esta proposta não muda o estoque nem a [lista de compra](../../bom/PROCUREMENT_2026-11-29.md), o [conceito da base móvel](../../mechanics/MOBILE_BASE_DIFFERENTIAL_V01.md) ou o [CAD V05](../design/INDUSTRIAL_DESIGN_V03_PATO.md).

## Detalhe da cabeça

[Prancha · Nano e fenolite lado a lado](../diagrams/pato-nano-e-fenolite.svg). A perfurada é a própria adaptadora passiva no protótipo: recebe conectores e resistores no lado superior e fios soldados para interligar ilhas individuais no verso. A Nano continua parafusada no suporte e removível. Um chicote curto com bloco(s) fêmea nos cabeçalhos de 2,54 mm pode ligar Nano e adaptadora, com identificação de orientação e alívio de tração. O conector do lado da perfurada deve ser de furo passante ou instalado em uma plaquinha própria. A câmera e o alto-falante vão aos conectores dedicados da Nano; o microfone já está onboard. A corrente dos servos não passa pela adaptadora de sinais. A geometria, conectores e continuidade ainda não foram ensaiados.
