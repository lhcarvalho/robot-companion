# Granite 4.2 8B, Mistral Small e DeepSeek

Três perguntas sintéticas em PT-BR (céu azul, dia de chuva, curiosidade sobre patos), ordem alternada, mesma instrução do Pato, retenção zero solicitada, máximo de 128 tokens e sem streaming. Granite e DeepSeek com raciocínio desativado. Tempo da chamada até o JSON completo; não inclui áudio e não foi medido na Nano.

| Modelo | Tempos (s) | Mediana (s) | Total cobrado (US$) |
| --- | --- | ---: | ---: |
| ibm-granite/granite-4.2-8b | 5.132 / 4.872 / 5.12 | 5.120 | 0.000041910 |
| mistralai/mistral-small-24b-instruct-2501 | 5.08 / 4.936 / 5.388 | 5.080 | 0.000020780 |
| ~deepseek/deepseek-flash-latest | 5 / 5.16 / 5.044 | 5.044 | 0.000141528 |

Granite usou CoreWeave nas três chamadas, Mistral usou DeepInfra e o alias DeepSeek resolveu para V4.1 Flash 1017 via Reka, Nebius e Morph. No ensaio, as medianas ficaram próximas; Granite custou cerca de duas vezes Mistral e inventou patas dianteiras para patos. Uma rodada não basta para inferir desempenho ou qualidade geral. O firmware permanece no Mistral; nenhum áudio, credencial ou dado pessoal foi enviado no teste.
