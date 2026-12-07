# Instalação de Claude no Nano

A gravação da imagem app do ESP32-P4 foi verificada integralmente e o Nano reiniciou. SHA-256: `75b93af45cdd8ceda8f4cf639022e87b0dc96e172de450e4a83ff9461f3b6299`. Os eventos PATO CLAUDE READY e PATO STT WIFI OK confirmaram que a configuração volátil chegou e o Wi-Fi conectou. Não foram gravadas chaves no firmware ou no Git.

Na API direta foram confirmados Haiku padrão, encaminhamento de uma pergunta complexa, quatro desenhos validados no parser C e Opus 5.5 com usage.speed fast. O teste de ponta a ponta na placa deve usar “modo complexo: …” após o despertar para forçar o Opus, e confirmar no log o status 200 em modo fast-request (o extrator só aceita 200 lógico se a API confirmou fast).
