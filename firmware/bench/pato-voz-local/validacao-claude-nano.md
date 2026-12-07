# Instalação de Claude no Nano

A gravação da imagem app do ESP32-P4 foi verificada integralmente e o Nano reiniciou. SHA-256: `75b93af45cdd8ceda8f4cf639022e87b0dc96e172de450e4a83ff9461f3b6299`. Os eventos PATO CLAUDE READY e PATO STT WIFI OK confirmaram que a configuração volátil chegou e o Wi-Fi conectou. Não foram gravadas chaves no firmware ou no Git.

Na API direta foram confirmados Haiku padrão, encaminhamento de uma pergunta complexa, quatro desenhos validados no parser C e Opus 5.5 com usage.speed fast. O teste de ponta a ponta na placa deve usar “modo complexo: …” após o despertar para forçar o Opus, e confirmar no log o status 200 em modo fast-request (o extrator só aceita 200 lógico se a API confirmou fast).

## Resultado do teste de voz

O Pato captou a frase de despertar, a transcrição retornou HTTP 200 e o Nano registrou `PATO CLAUDE model=claude-opus-5-5 mode=fast-request action=chat status=200`. O firmware só aceita esse status quando `usage.speed` é `fast`. Nenhuma rota de fallback apareceu nesse turno. A qualidade audível da resposta e a confirmação visual dos desenhos não foram inferidas do log.

### Interrupção de áudio

No mesmo teste, Luiz ouviu a fala começar e parar no meio. O log registrou `PATO VOICE CLOUD END kokoro http=200 bytes=296998 result=-1 elapsed_ms=17041`. O transporte de texto do Opus concluiu; -1 no TTS significa interrupção depois do início da reprodução. O log não distingue leitura HTTP incompleta de falha de escrita de áudio. O fallback local não reinicia uma resposta já iniciada. Proposta ainda não aplicada: concluir/validar o download por frase antes de tocar e aplicar fallback apenas à frase que falhou.
