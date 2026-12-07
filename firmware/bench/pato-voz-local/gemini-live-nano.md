# Gemini 4 Live no ESP32-P4 Nano: modo de bancada

Acione pela configuração USB com PATO GEMINI e linhas SSID, senha, chave OpenRouter, chave Claude, chave Gemini e epoch, nessa ordem. Credenciais em RAM; não constam no binário nem no repositório. PATO CLAUDE ou PATO STT mantêm os modos anteriores. Somente a fala captada após a palavra de despertar é enviada. Não usa a câmera e ainda não liga ferramentas de desenho no modo Gemini. Voz normal, toque, olhos e outros comandos dos modos anteriores não são substituídos no build.

O Nano fala direto com o Gemini, sem gateway ou PC. Faz uma sessão WebSocket/TLS por turno com certificado validado, envia PCM 16 kHz em clientContent, espera áudio PCM 24 kHz e conclusão, fecha TLS e toca no I²S. A entrada tem um único turno lógico; os frames WebSocket menores apenas protegem o limite de escrita TLS e não equivalem à conversa contínua. Retém no máximo um turno e buffers limitados, sem logar a fala ou os segredos. Se a API falhar antes de começar a tocar, retorna ao fluxo Whisper → Claude → Kokoro. Após reprodução parcial, não repete a fala via fallback.

Para reproduzir o build de bancada, copie pcm-frases para pcm-gemini-live e sobreponha estes arquivos e pato_stt.c; use build_gemini_live.py como build.py. Componentes do ESP-IDF 5.5.5 já incluídos no link de bancada; o build usa a infraestrutura e referência PCM descritas nos testes anteriores. SHA-256 da imagem ESP32-P4: **2f730aaf9fcd814a0208173209a1cff49307910c0181dd289dffcee42edfa22b**.

Verificado: compilação e partição do ESP32-P4; teste de host recompôs os blocos PCM da amostra de voz real da API em envelopes de teste e rejeitou taxa incorreta, Base64 inválido e interrupção. Ensaio de nuvem anterior verificou a API por turno. Instalação e verificação de microfone/alto-falante na placa ainda pendentes até o notebook voltar a expor a porta USB do Nano.

## Tentativa de instalação

O Windows identificou o Nano e o esptool iniciou a substituição da partição app. A COM5 desapareceu com 23,7% da transferência e não voltou na segunda checagem do Windows. A gravação não foi verificada; o app pode estar incompleto. Bootloader e tabela de partições não foram alvo. Imagem anterior verificada e preservada. Próximo passo: reconectar USB de dados, regravar o app com a imagem verificada e testar o turno via microfone.
