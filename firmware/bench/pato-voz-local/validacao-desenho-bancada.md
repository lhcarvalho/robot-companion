# Validação de desenhos na bancada

- Teste de API: Luna via OpenRouter, SSE, chamada mostrar_desenho concluída; 92 fragmentos, 203 bytes de argumentos para o coração. Sem catálogo. Parâmetros opcionais da conversa não são enviados na rota do desenho, porque com o filtro de parâmetros a combinação retornava HTTP 404.
- Testes do renderer: coração, carro, árvore de Natal e bolo reais passaram no parser C e na rasterização. Testes de intenção e limites também passaram.
- Compilação: ESP32-P4, 3.692.336 bytes, 44% livres na menor partição. SHA-256: `970055ee884a8c32a25b33e5a2e170e5151c62eb56fb66ddf8d52a7b467af4c0`.
- Imagem gravada e verificada no Nano v3.2; apenas a partição do app foi alterada. Wi-Fi reativado e confirmado no firmware. A versão anterior permanece disponível para retorno.
- Confirmação visual ainda pendente: coração por quatro segundos, orientação e retorno dos olhos. Depois verificar toque e uma resposta de voz normal.
