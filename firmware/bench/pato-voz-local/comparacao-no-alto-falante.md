# Comparação no alto-falante do Pato

O som metálico persistiu após o ensaio de equalização. A imagem de bancada A/B adiciona o comando “teste de voz” após “Olá, ESP”. Depois que o Whisper reconhece esse comando, o firmware evita o DeepSeek e fala a frase fixa em dois trechos: eSpeak da Nano, pausa de aproximadamente 1 s, e pré-render de referência (Piper, faber, para a mesma frase). Para outras perguntas, a conversa e seus ajustes permanecem iguais.

Os trechos compartilham I²S, codec, amplificador, alto-falante e equalização, em um fluxo PCM mono de 48 kHz. O trecho com maior nível ativo estimado é atenuado; nenhum recebe ganho adicional. A referência foi sintetizada previamente, não roda inferência Piper na Nano. Se apenas o primeiro trecho tiver o defeito, investigar síntese ou preparação de PCM; se ambos tiverem, conferir saída e condições acústicas com a referência fora do Pato.

O reconhecimento do comando e a atenuação passaram em teste de software; a imagem cabe em app0. Qualidade depende da escuta na Nano. Não publicar a imagem integrada, arquivos de voz, gravações pessoais ou credenciais.
