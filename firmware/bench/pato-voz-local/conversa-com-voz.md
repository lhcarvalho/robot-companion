# Resposta falada do Pato

Base: firmware de conversa `a2d4c917` (WakeNet «Olá, ESP», Whisper, DeepSeek e resposta na tela). Depois de uma resposta válida, o texto vai também ao eSpeak NG local com o [perfil aprovado](perfil-aprovado.md). Não há novo serviço de síntese nem mudança na rota de transcrição. A entrada do reconhecedor fica silenciada durante a fala e pelos 500 ms seguintes. Se a síntese falhar, o texto permanece na tela. Não registrar credenciais, áudio ou respostas na serial ou no Git.

O protótipo integra o motor na compilação privada de bancada com ESP-IDF 5.5.5. Dois textos sintéticos geraram amostras PCM dos dois sinais no teste de software. Os testes existentes de escuta, olhos, gravação e paginação passaram. A imagem compilada tem 3.248.992 bytes e cabe na partição `app0`. O binário integrado não é distribuído neste repositório; separar a avaliação de licenças do teste na placa.

A imagem foi gravada e verificada apenas na partição do aplicativo. A Nano iniciou a animação, «Olá, ESP» e a síntese local e conectou ao Wi-Fi. A confirmação de uma resposta falada real ainda está pendente.
