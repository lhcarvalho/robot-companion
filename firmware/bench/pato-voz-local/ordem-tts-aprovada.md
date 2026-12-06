# Ordem de voz na conversa

Ordem escolhida: Fish S3 Pro grátis → HeyGen Turbo grátis → Kokoro → Gemini 3.8 Flash Lite → eSpeak gerado na Nano. A próxima opção só entra se a anterior falhar antes do áudio; em caso de interrupção durante fala, não reinicia a resposta em outra voz. O teste de software verificou a ordem para falhas nas quatro posições, saída na primeira reprodução válida e preservação da rota local quando todas falham.

Os serviços de TTS recebem apenas o texto da resposta; os dois gratuitos podem retê-lo. Não há mudança de configuração da conta nem alteração nas regras aplicadas ao áudio do microfone e ao texto enviado a Whisper/DeepSeek. Se a Nano já tiver uma resposta em texto, o eSpeak não precisa de rede para falar; a cadeia de conversa completa ainda precisa da rede. Os comandos individuais de bancada continuam disponíveis.

Implementação de bancada: [cliente HTTP](pato_cloud_voice.c), [ordem dos modelos](pato_voice_order.h). O protótipo não publica binários, chaves ou gravações no Git.
