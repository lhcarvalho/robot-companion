# Perfil de voz local aprovado para o piloto

Testado na Nano ESP32-P4 com eSpeak NG e a correção de escala PCM com sinal (`095a7ae`).

| Ajuste | Valor | Comando serial |
| --- | --- | --- |
| Timbre | 2 (`pt-br+m2`) | `c timbre 2` |
| Velocidade | 155 palavras/min | `c rate 155` |
| Tom | 75 | `c pitch 75` |
| Entonação | 80 | `c range 80` |
| Pausa extra entre palavras | 20 ms nominais | `c gap 2` |
| Volume do sintetizador | 100/100 | `c volume 100` |
| Ganho digital | 100% (0 dB, sem amplificação extra) | `c gain 100` |

O perfil foi aprovado ouvindo a frase de bancada após ajustar uma variável por vez. Os comandos alteram a sessão em RAM; este registro não altera os valores de inicialização nem integra a fala ao firmware de conversa. Use `s` para conferir os ajustes antes de repetir o teste.
