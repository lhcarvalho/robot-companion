# Comparação de quatro vozes online

Medição fora da Nano, três conexões novas por modelo, mesma frase sintética em PT-BR, do início do POST ao primeiro bloco com áudio não silencioso:

| Modelo | Voz | Mediana | Intervalo |
| --- | --- | ---: | ---: |
| Kokoro 82M | pm_alex | 4,46 s | 3,42–4,85 s |
| Fish S3 Pro gratuito | padrão | 4,78 s | 4,37–4,82 s |
| HeyGen Voice Turbo gratuito | nadine | 5,15 s | 5,09–5,62 s |
| Gemini 3.8 Flash Lite TTS | Puck | 6,37 s | 4,71–6,42 s |

Kokoro e Gemini retornaram PCM mono 24 kHz; Fish e HeyGen, 44,1 kHz. A Nano converte para a saída comum de 48 kHz; testes de software validaram comandos, divisão em bytes e contagem/nível na conversão de 44,1 kHz. As latências acima não são medidas da placa nem do fim da pergunta até a fala.

Comandos de bancada após “Olá, ESP”: “voz online” (Kokoro), “voz gemini”, “teste quatro” (Fish), “teste cinco” (HeyGen). O fluxo normal continua no Kokoro com retenção zero pedida e voz local de reserva. Rotas gratuitas não atenderam à política de retenção zero; a permissão para o ensaio é implementada apenas nos comandos específicos, e o texto enviado é uma frase fixa, não a conversa. Não foi alterada nenhuma configuração da conta. Sem publicações de binário, gravações ou credenciais.
