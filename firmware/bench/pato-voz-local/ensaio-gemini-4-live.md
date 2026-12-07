# Gemini 4 Live: teste da chave e troca de áudio

Sessão WebSocket `v1beta.GenerativeService.BidiGenerateContent`, modelo `models/gemini-4-live`; a chave foi inserida temporariamente no teste, não salva. Teste em ambiente de nuvem, sem alterar o Nano, sem usar seu microfone e sem enviar voz de pessoa real.

- Áudio → áudio: fala sintética em pt-BR de 4,36 s, enviada por `clientContent` em um bloco PCM 16 kHz com `turnComplete=true`. API devolveu áudio PCM 24 kHz em 14 blocos, 2,64 s, com `turnComplete`. Primeiro áudio 567 ms após enviar a requisição, sem contar abertura da sessão (4,90 s), captura ou reprodução física. Uso registrado: 110 tokens de áudio de entrada e 72 de saída.
- Controle texto → áudio em `realtimeInput.text`: primeiro áudio aos 637 ms, 24 blocos, 5,02 s de voz.
- Voz em pedaços: `realtimeInput.audio` com atividade explícita e com detecção automática não devolveu voz dentro da janela dos testes; a variante legada `mediaChunks` também não demonstrou resposta. Não concluir que a transmissão contínua esteja validada. Para testar no Pato, começar com voz por turnos, manter o firmware Claude/Kokoro como alternativa e depois testar áudio em streaming com o SDK oficial e microfone consentido.
