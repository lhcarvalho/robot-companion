# Mistral Small 3 x DeepSeek Flash Latest

3 perguntas sintéticas em português, mesma instrução do Pato, alternância da ordem, resposta completa sem streaming. Retenção zero solicitada em ambos. Cronômetro inicia antes da requisição HTTP e termina depois do JSON completo; não inclui transcrição nem voz.

| Modelo | Segundos | Mediana | Custo total observado |
| --- | --- | --- | --- |
| Mistral Small 3 2501 (DeepInfra) | 5,343 / 4,820 / 5,025 | 5,025 s | US$ 0,00002046 |
| DeepSeek Flash Latest (V4.1 Flash 1017; três provedores) | 5,155 / 5,108 / 5,424 | 5,155 s | US$ 0,000086315 |

Amostra pequena: o custo de texto foi 76% menor no Mistral; a diferença de latência não demonstra vantagem estável. O teste da Nano troca apenas o modelo da resposta; Whisper e a ordem de TTS são mantidos. Sem dados pessoais ou chaves neste registro.
