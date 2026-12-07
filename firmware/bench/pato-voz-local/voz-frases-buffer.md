# Reprodução de voz frase por frase

Mantém Haiku/Opus, Whisper, voz Kokoro pf_dora e voz local existentes. O produtor divide texto na pontuação, preserva UTF-8 e limita cada trecho a 148 bytes. Em respostas normais, o Nano só libera a frase ao alto-falante quando o HTTP confirmou uma resposta PCM completa e alinhada. O download por frase tem limite de tempo e de 1,2 MB em PSRAM. Se falhar antes de tocar, a frase cai para a voz local, sem repetir trechos anteriores. Falha de I²S após início é reportada como interrupção e não dispara repetição às cegas. As etapas de download e saída são diferenciadas no log. Os modos de diagnóstico e a ordem da fila foram preservados.

Testes de host: limite, frases curtas, abreviatura, decimal, UTF-8 e rejeição de PCM incompleto, vazio, desalinhado ou acima do limite. Compilação ESP32-P4 bem-sucedida. Para reproduzir o firmware de bancada, copie os arquivos do build Claude para pcm-frases com os arquivos desta revisão e salve build_frases.py como build.py, seguindo a mesma estrutura ESP-IDF de bancada.

## Bancada

Imagem do app ESP32-P4 gravada e verificada. SHA-256: `e6e95e1573f284beffb7807da2d19c4154c0eaa40187c45c5041016c5a6461a6`. Nano reiniciado, Wi-Fi e configuração da Anthropic confirmados. Firmware anterior preservado para retorno. Aguardando o teste de voz para confirmar a reprodução completa no alto-falante.

No teste por voz da sequência corrigida, Whisper e Opus 5.5 Fast retornaram sucesso. As duas chamadas Kokoro registraram HTTP 200 e `result=1` (385.200 e 274.800 bytes), sem fallback no log. O teste técnico da reprodução terminou sem erro; a impressão audível do usuário foi solicitada separadamente.
