# Bancada «Olá, ESP»

Teste local do P4 Nano, sem Wi-Fi, OpenRouter ou gravação de áudio. O modelo português `wn10_pt_olaesp` é empacotado dentro da aplicação para não alterar a tabela de partições. O ES8311 usa o caminho de áudio da Waveshare a 48 kHz; o aplicativo filtra e reduz para mono PCM 16 kHz antes de alimentar o WakeNet. A confirmação é um bip curto local e uma linha serial com a contagem.

A imagem `df10998` (1.206.144 bytes) compilou e foi gravada apenas no app0 com cópia de segurança do programa de voz. O modelo iniciou e informou `PATO WAKE READY wn10_pt_olaesp 512`; o microfone entregou amostras, verificado pelos picos de amplitude. Ainda falta a confirmação física da ativação e do alto-falante.

Protocolo: dizer «Olá, ESP» três vezes a cerca de 30 cm, com ao menos dois segundos de intervalo. Contar ativações e bipes. Testar fala comum separadamente para observar disparos indevidos. Este teste não reconhece «Oi, Pato» nem processa perguntas.
