# Banco de Wi-Fi do Pato (ESP32-P4 Nano + ESP32-C5)

Esta imagem de teste é separada dos programas de olhos e voz. Ela compara uma varredura passiva e outra ativa e registra a quantidade de redes encontradas, sem mostrar os nomes, conectar ou armazenar senhas.

## Resultado de bancada, 2026-12-06

- Placa Waveshare ESP32-P4-NANO-WIFI6-DB com P4 rev. 3.2, flash de 16 MB e antena externa conectada.
- Imagem de teste ESP-IDF 6.0.2 (`4879d6d`): conferida antes da gravação; host C5 com SDIO no slot 1. Aplicativo gravado e verificado na partição ativa, sem trocar bootloader, tabela de partições ou firmware do C5.
- A execução registrou `Guru Meditation Error: Core 0 panic'ed (Illegal instruction)` antes de produzir qualquer resultado de varredura. Isso não valida nem descarta a operação do rádio. O aplicativo de voz anterior foi restaurado e a gravação verificada.
- Reteste: compilar com ESP-IDF 5.5.5 para aproximar a base do SDK Arduino instalado. Conservar o ELF do teste para permitir decodificar um eventual erro de inicialização.

- O primeiro teste 5.5.5 (`0307a5b`) também falhou ao iniciar. O ajuste para cache L2 256 KB/linhas de 128 B, PSRAM 200 MHz e revisão mínima v3.1 (`5f3228f`) permitiu iniciar a aplicação, acessar o C5 por SDIO e completar uma varredura passiva, que retornou zero redes. Nesse mesmo boot o driver não conseguiu consultar o MAC do rádio. A segunda e terceira varreduras não produziram resultado dentro da janela observada. O programa anterior de voz foi restaurado e a gravação verificada.
- Novo teste (`0735869`), nas condições normais do Wi-Fi doméstico, sem depender de um hotspot: rádio retornou `ESP_OK`, varredura passiva detectou 62 registros de pontos de acesso e ativa detectou 58. Ambas terminaram. Sem associação, identificação de rede, credenciais ou troca do firmware do C5. A identificação e conexão com uma rede específica ficam para a próxima etapa.

A sequência de aceitação é: detectar redes, conexão com IP, HTTPS e então uma chamada de texto pelo OpenRouter. Nenhuma credencial deve entrar no código, nos logs ou no repositório.


## Conexão e critério do piloto de voz

Com `idf.py -DPATO_JOIN=ON app`, compilar o teste isolado de associação e DNS. O teste recebe os dados temporariamente pela serial USB, não ecoa os dados e usa a RAM para a configuração da rede. O primeiro ensaio chegou à entrada serial, mas a rejeitou antes de tentar associar. A voz anterior foi restaurada e verificada. O reteste separa erros de sincronização, entrada, associação e DNS.

Para aprovar o comportamento de voz, o notebook não fará parte do caminho: gravar o firmware, desconectar o USB de dados e alimentar o Pato por uma fonte USB. Um toque dispara uma gravação curta em português; o Pato envia o áudio por HTTPS e recebe o áudio de resposta. O serviço de voz faz STT/TTS em pt-BR e chama o DeepSeek Flash via OpenRouter. A escolha do serviço de voz ainda está pendente. A placa não deve ter as chaves dos provedores. Começar o piloto com fala de um adulto e sem armazenar as gravações.


O reteste `5b6a834` passou: a Nano associou à rede autorizada, recebeu IP e resolveu `openrouter.ai` por DNS diretamente. Não houve requisição HTTPS nem chamada a um modelo. O programa de voz anterior foi restaurado e a gravação verificada. As credenciais não foram adicionadas ao projeto.

O usuário aprovou testar a ativação local por voz após validar o Wi-Fi, sem botão como requisito para o teste de ativação. Começar com uma palavra pronta suportada no P4, sinal visível ao ativar e detecção de pausa para encerrar a captura; testar a frase personalizada «Oi, Pato» separadamente. Não transmitir áudio antes da ativação e não guardar gravações no piloto.


## Teste autônomo de texto

`idf.py -DPATO_LLM=ON app` gera a imagem que faz uma única chamada HTTPS ao DeepSeek V4 Flash via OpenRouter. A compilação não recebe dados da rede nem chave. A configuração temporária é transferida pela serial, sem eco, e a inicialização seguinte a remove logicamente antes de usar. Recomenda-se revogar a chave de bancada após o teste; a exclusão lógica não é apagamento físico da flash. Apenas o status HTTP e a verificação da resposta ficam no resultado da bancada.

A imagem `98bc209` foi verificada e gravada em `app0` com backup cobrindo a área afetada; o programa confirmou o preparo da configuração. O teste foi executado após RESET físico, usando o USB do notebook para alimentação. A chamada saiu da Nano pelo Wi-Fi, sem usar o notebook para fazer a requisição. O resultado persistido foi `PATO LLM RESULT 200 1`: HTTP 200 e confirmação da resposta de texto esperada. A variante de alimentação exclusiva por carregador não foi testada. Ativação, captação e resposta falada também não foram testadas nesta etapa. A chamada usa somente a frase sintética «Responda apenas: PATO OK», sem áudio nem dados pessoais.


Após ler o resultado, o aplicativo de voz anterior foi restaurado e a gravação verificada.

## Próximo marco: ativação local

Testar [`wn10_pt_olaesp` do ESP-SR 2.6.2](https://components.espressif.com/components/espressif/esp-sr/versions/2.6.2/readme), frase «Olá ESP», no P4 com o ES8311 mono PCM 16 kHz. O teste local deve dar um sinal visível ao reconhecer a frase e nenhum sinal ao ouvir uma conversa comum. Não fazer chamadas de rede nem salvar gravações. Antes de gravar, verificar como o modelo será carregado sem sobrescrever as partições existentes. A frase personalizada «Oi, Pato» e o fluxo completo de voz seguem separados.
