# Ensaio de equalização da voz em conversa

Teste de uma variável: atenuação de 2,5 dB em 1,6 kHz (Q 2,1). O [filtro](pato_voice_eq.h) roda uma vez no buffer PCM mono de 48 kHz após a síntese e antes de ligar o amplificador. Mantém o perfil de ritmo 160/intervalo 1, o codec e o ganho anteriores. Não altera texto, tela, captação ou OpenRouter.

Medição em software com tons sintéticos: −2,500 dB em 1.600 Hz, −0,009 dB em 200 Hz e −0,066 dB em 5.000 Hz. Testados também silêncio, limites do PCM e reinício do estado entre frases. A decisão depende da escuta na Nano; comparar a mesma frase com o celular e o alto-falante no mesmo lugar.

Sem gravações, transcrições ou credenciais no repositório.
