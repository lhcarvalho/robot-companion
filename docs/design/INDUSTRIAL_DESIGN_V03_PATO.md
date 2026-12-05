# Robot Companion — B / Pato (CAD V05)

Luiz escolheu a opção B em 2026-12-05. A V05 transforma a silhueta aprovada em geometria original: topo orgânico, bochechas largas, máscara em gota e bico fixo, sem acrescentar um servo. Não incorpora malhas do WonderDuck. A V04 permanece no histórico. **Estudo dimensional, não desenho de fabricação.**

| Referência nominal | V05 |
| --- | --- |
| Altura montada / topo da base | 150 / 44 mm |
| Cabeça móvel com bico | 106 × 92,3 × 88 mm, aproximadamente |
| Câmera / centro da tela abaixo do topo | 23 / 58 mm |
| LCD ativo / contorno nominal do módulo | 40,8 × 30,6 / 58 × 35 mm |
| Contorno nominal da câmera OV5647 / protrusão do bico além do plano da máscara | 32 × 32 / 18,6 mm |

A câmera desceu 4 mm em relação à V04 para liberar o topo mais estreito; o LCD também desceu 4 mm. Na projeção, assumindo os dois módulos centrados, sobra uma faixa vertical de 1,5 mm entre os contornos. O CAD oferece `show_boards=true`: os dois volumes de PCB são externos de referência, não cavidades de montagem. No contorno externo do sólido, as amostras da frente das placas a Y = −21 e −30 mm deram margens mínimas em profundidade de ~2,9 mm (câmera) e ~3,9 mm (LCD), antes de parede, suporte, conectores ou tolerâncias. O datum da lente e a profundidade da PCB são provisórios. Checar o foco, a saída da fita CSI e do cabo do LCD e a posição da lente na placa recebida antes de projetar a abertura. Waveshare indica [43° no catálogo](https://www.waveshare.com/RPi-Camera-B.htm) e [75,7° no FAQ](https://www.waveshare.com/wiki/RPi_Camera_%28B%29); não fixar o rebaixo ou o ângulo neutro até comparar uma grade a 50 cm e 1 m com a lente livre e com um recorte de papelão.

O pivô de referência está a Z = 67 mm. Em uma varredura amostrada de inclinação de −20° a +20°, o ponto mais baixo da cabeça com bico ficou a Z ≈ 55,4 mm, 11,4 mm acima do plano superior da base; girar em torno de Z não muda essa altura. Isso verifica só a separação vertical da base no modelo, **não** a passagem pelo colar, nem as folgas reais de servo e cabo. Usar os Feetech HD-1910-C001 reais, inclusive nos extremos combinados, para concluir a [validação mecânica](https://github.com/lhcarvalho/robot-companion/issues/5).

Mantêm-se o núcleo superior destacável, a base móvel com duas rodas e apoio traseiro passivo, a alternativa fixa, a bateria na base, o acoplamento manual desenergizado e o toque capacitivo nativo. Na bancada, manter um eletrodo. Para a carcaça, prever três zonas independentes: topo, bochecha esquerda e bochecha direita, com cobre oculto atrás do plástico. Dimensões e passagem dos fios ainda precisam de validação. Ver [registro de bancada](../hardware/pato-native-touch-bench.md). Casca e base são volumes de referência e os dois eixos são só prévia geométrica. Não há alteração de BOM, firmware ou critérios de segurança.

[SCAD](../../mechanics/cad/industrial_reference_core_mobile_v05.scad) · [PNG](../../mechanics/exports/industrial_reference_core_mobile_v05.png) · [STL](../../mechanics/exports/industrial_reference_core_mobile_v05.stl) · [GLB](../../mechanics/exports/industrial_reference_core_mobile_v05.glb). Use `exploded=true` para exibir a separação, `base_variant="desk"` para a base fixa, e `pan` / `tilt` para visualização. O GLB tem objetos nomeados separados; não possui juntas ou animação.
