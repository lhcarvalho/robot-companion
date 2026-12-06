# Teste isolado de conversão

O comando “teste dois”, após “Olá, ESP”, usa uma única síntese da mesma frase e mantém equalização, ganho, ritmo e alto-falante. A primeira reprodução usa a conversão anterior (repetição de amostras) e a segunda usa interpolação sinc de 24 pontos com janela Kaiser e 64 fases para PCM de 48 kHz. A pausa permite distinguir os trechos. “Teste de voz” continua comparando eSpeak e referência Piper. Conversa normal usa o caminho anterior.

O teste de software validou contagem de amostras, limites do buffer, ganho DC e amplitude de um tom de 1,6 kHz (razão 0,99991). Resultado acústico ainda não confirmado. O pré-render e a imagem integrada não fazem parte do Git.
