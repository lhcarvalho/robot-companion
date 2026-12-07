# Pato: resposta falada com streaming

## Antes e depois na bancada de rede

Chamadas realizadas em 2026-12-06, pela mesma saída cloud, em três séries de cinco perguntas sintéticas em português (céu azul, chuva, patos, ronronar, borboleta). Não entra fala humana, Whisper, VAD, alto-falante ou I2S. A medição total é do início da requisição LLM até o primeiro byte de PCM confirmado pelo Content-Type. Os tempos do Mistral são até o texto **inteiro**, pois não havia streaming: sem TTFT ou fronteira observável antes disso. A primeira amostra de cada série reaproveitada começa fria. O controle usa Mistral/Fish com conexões reaproveitadas, mantendo o restante do fluxo anterior.

| Turno | Antes: LLM completo (ms) | Antes: TTS primeiro byte (ms) | Antes: total, conexões novas (ms) | Controle: total Mistral/Fish, keep-alive (ms) | Depois: TTFT (ms) | Depois: 1ª frase (ms) | Depois: TTS primeiro byte (ms) | Depois: total Gemma/Kokoro, keep-alive (ms) | Depois: custo LLM (US$) |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 5411 | 5365 | 10778 | 9464 | 4444 | 4542 | 4613 | 9156 | 0.0000181 |
| 2 | 4809 | 4603 | 9413 | 942 | 174 | 353 | 739 | 1092 | 0.0000208 |
| 3 | 10578 | 4464 | 15043 | 787 | 173 | 261 | 360 | 621 | 0.0000208 |
| 4 | 5009 | 4579 | 9589 | 976 | 159 | 229 | 384 | 614 | 0.0000313 |
| 5 | 4751 | 4519 | 9271 | 963 | 226 | 295 | 299 | 594 | 0.0000281 |

Medianas dos cinco turnos: 9.589 ms / 963 ms / 1.092 ms nos três totais. Excluindo a primeira amostra fria das duas séries keep-alive: 952,5 ms (controle) versus 617,5 ms (candidato). Amostra pequena, ordem não aleatorizada entre séries, e o proxy do ambiente aumenta a latência das novas conexões; não extrapolar para a placa. O fluxo candidato enviou contexto de até quatro pares pergunta/resposta e, no ensaio, a última frase do turno foi sintetizada após terminar o primeiro trecho; não houve operação real dos servos, gravação ou mistura de voz.

O custo LLM somou US$ 0.00003265 antes, US$ 0.00003513 no controle e US$ 0.00011910 no candidato. Não inclui o custo do Kokoro: a resposta de áudio bruta não retornou custo no cabeçalho consultado; não atribuir custo zero à rota paga.

## Implementação candidata

- O firmware chama Whisper, LLM e TTS diretamente; não há servidor intermediário no Pato.
- Gemma 4 26B A4B com fallback Luna; SSE, modelos ordenados, raciocínio desligado, retentativa sem o campo caso a primeira requisição retorne 400, seleção por latência, limite de 150 tokens e quatro pares de contexto somente na RAM. Mantém retenção zero pedida nas chamadas de texto. TTFT, primeira frase e custo, quando informado, ficam no serial sem texto derivado do microfone.
- A primeira frase completa é enviada por fila enquanto chegam os tokens seguintes. Kokoro com voz pf_dora entrega PCM; o download e o I2S usam tarefas distintas e uma fila circular de áudio na PSRAM. Rota local eSpeak de reserva quando não houver áudio iniciado; se já houver áudio, não reinicia a mesma frase em outra voz. Comandos de voz e demos existentes preservados.
- Reaproveitamento do cliente TLS do LLM e do TTS após drenagem completa, sem reutilizar clientes que deram erro. A gravação não contém chave. A chave continua provisionada em RAM, sem migrar para NVS/servidor.
- Timeout de aproximadamente cinco segundos antes de áudio, acompanhado nos loops de leitura; não é garantia rígida de cinco segundos para uma operação bloqueante. O erro de LLM antes de qualquer frase gera um pedido de repetição em eSpeak, não um clipe pré-gravado.

## Pendências para validar na Nano

Medir cinco pares antes/depois num áudio externo, marcando o último som do usuário e o primeiro som de cada resposta do robô, e comparar com os logs seriais do candidato. **Os números desta tabela não são t_to_speech nem demonstram a meta acústica.** TTFT real da versão anterior não é reconstruível do HTTP não streaming. O fallback Luna não entrou nas cinco chamadas medidas; uma chamada isolada com as mesmas regras de retenção zero retornou HTTP 200, texto e [DONE]. O código permite iniciar a segunda requisição enquanto o áudio já baixado da primeira frase ainda é reproduzido; a segunda frase só entra no I2S quando a primeira termina. Sem validação acústica, ainda não há garantia de transição sem intervalo. Não foi feito aquecimento TLS durante VAD. A versão atual Mistral/Fish permanece na placa até capturar a linha de base acústica. Teste unitário do parser SSE passou e a imagem candidata compilou e coube na partição.


## Decisão de integração

Depois dos ensaios de rede, Luiz escolheu **Luna como principal e Kokoro pf_dora como voz**. Gemma passa a reserva do texto; eSpeak continua como reserva de voz. [Comparação com a mesma voz](luna-vs-gemma.md). A revisão para a placa trata períodos transitórios sem bytes no SSE, faz uma nova tentativa de transcrição em falha de transporte e registra o modelo efetivamente servido. A pedido de Luiz não será exigida nova gravação ou cronômetro: o critério de aceitação agora é um turno completo na Nano, do microfone à reprodução, com confirmação de Luna e Kokoro no log. A tabela acústica preserva a linha de base; não deve ser preenchida com números internos ou com respostas interrompidas.

## Teste funcional no hardware

O Luna devolveu texto em streaming com HTTP 200 em um turno; nesse turno, duas chamadas ao Kokoro falharam antes dos cabeçalhos e o dispositivo usou o eSpeak. A revisão mantém Luna como principal e tenta nova conexão do Kokoro quando a primeira falha antes do áudio, liberando a conexão ociosa do LLM quando necessário. No reteste, Whisper retornou 200 e Kokoro completou o áudio da primeira frase com HTTP 200, mas o stream do Luna terminou com erro de transporte antes da confirmação de término. Não é validação de um turno completo. Ainda não se demonstrou a causa do erro intermitente. O firmware experimental continua provisionando Wi-Fi e chave só em RAM; não se mudou eFuse nem se persistiu a chave.

### Validação da versão sequencial

A Nano recebeu toda a resposta SSE do Luna, encerrou a conexão do LLM e só então chamou o Kokoro em uma única requisição. O PCM continuou em streaming. No teste funcional de Luiz, transcrição HTTP 200, `model=luna` HTTP 200, Kokoro HTTP 200, 499.200 bytes e `result=1`, sem início de reprodução local. O log de conclusão do worker externo usa um rótulo histórico de TTS local mesmo quando a reprodução foi inteiramente Kokoro; o modo de início e o resultado da rota confirmam a voz usada. Não houve nova rodada de cronometragem, como solicitado. A versão permanece na Nano.
