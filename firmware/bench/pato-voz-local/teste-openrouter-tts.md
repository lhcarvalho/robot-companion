# TTS OpenRouter na Nano

A bancada comparou três conexões novas por modelo com a mesma frase pública. Do POST ao primeiro PCM não silencioso: Kokoro 4,62–4,71 s, mediana 4,69 s; Eleven Flash 4,69–4,72 s, mediana 4,71 s. A rede de bancada não é a da Nano. Uma chamada adicional Kokoro fixada em `deepinfra/us` recebeu PCM mono 24 kHz e primeiro áudio em 4,61 s. Todas pediram ZDR e coleta de dados desativada, sem verificação independente de retenção do serviço.

A imagem de bancada escolhe `hexgrad/kokoro-82m`, voz `pm_alex`, provedor `deepinfra/us`, sem fallback de provedor. A Nano envia só o texto a sintetizar após o DeepSeek; roteiro normal da pergunta permanece. Começa a tocar após até 150 ms de amostras iniciais, com conversão PCM24 kHz→48 kHz e sem ganho adicional. Se o TTS falhar antes da reprodução, usa eSpeak no dispositivo. Se falhar no meio não repete a frase. Mantém tela e gate do microfone.

Depois de “Olá, ESP”, ‘voz local’ e ‘voz online’ tocam a mesma frase fixa, pulando DeepSeek. `PATO VOICE START` mede, respectivamente, do início do TTS e do começo da transcrição até a primeira escrita de PCM na saída. A medida real entre parar de falar e ouvir a voz inclui também silêncio detectado, áudio inicialmente mudo e tempo do alto-falante; pode ser aferida com gravação. Os diagnósticos anteriores continuam. Não há áudio pessoal, chaves ou binários no Git.
