# Triagem de vozes MBROLA

A melhora do reamostrador eSpeak foi pequena. Antes de portar MBROLA para a Nano, a comparação usa uma frase sintética idêntica em quatro trechos: eSpeak NG `pt-br+m2` como controle, MBROLA `br1`, `br2`, `br3`, nessa ordem. Diretrizes iguais de velocidade (160), tom (75) e intervalo (1) nos comandos do eSpeak NG; ajustes internos de cada voz não equivalem necessariamente. O áudio foi pré-renderizado na bancada e nivelado pelo RMS dos trechos ativos, sem pico acima de −3 dBFS. O áudio da Nano não foi alterado.

As bases originais consultadas medem 5.457.022, 9.831.512 e 10.286.368 bytes, respectivamente. Isso não equivale ao tamanho após conversão para Mimbrola. Validar tamanho convertido, licença, integração no P4 e latência somente após eleger a voz. Nenhuma base, gravação ou credencial acompanha este registro.
