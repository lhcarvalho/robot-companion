# Luna vs. Gemma, ambos em streaming e com Kokoro

Mesma voz PCM pf_dora, perguntas sintéticas em PT-BR, ordem alternada, conexões separadas e reutilizadas por modelo, retenção zero solicitada. Não inclui Whisper, VAD nem medição acústica. O custo mostrado é o da geração de texto. As duas séries começaram frias; o Gemma teve um timeout no primeiro par, e só aquecemos os dois fluxos a partir do terceiro.

| Turno | Até 1º byte de áudio Gemma (ms) | Luna (ms) | TTFT Gemma (ms) | Luna (ms) | Custo Gemma (US$) | Luna (US$) |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | timeout | 6800 | — | 3873 | — | 0.0000254 |
| 2 | 5812 | 1001 | 2170 | 439 | 0.0000208 | 0.0000311 |
| 3 | 893 | 824 | 460 | 393 | 0.0000217 | 0.0000374 |
| 4 | 896 | 1000 | 199 | 427 | 0.0000302 | 0.0000443 |
| 5 | 685 | 1393 | 181 | 413 | 0.0000361 | 0.0000500 |

Nos turnos 3–5, mediana de 893 ms com Gemma e 1.000 ms com Luna. Nos quatro pares com sucesso (2–5), Luna custou cerca de 50% a mais na etapa de texto. A amostra é pequena. Nas respostas, Luna incluiu que gatos também ronronam com medo ou dor e explicou que a borboleta se transforma dentro da crisálida. Não é uma avaliação geral de exatidão. O Luna não foi alterado para principal na Nano neste ensaio; foi comparado como principal na bancada de rede.