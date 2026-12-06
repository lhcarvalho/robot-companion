# Bancada «Olá, ESP»

Teste local do P4 Nano, sem Wi-Fi, OpenRouter ou gravação de áudio. O modelo português `wn10_pt_olaesp` é empacotado dentro da aplicação para não alterar a tabela de partições. O ES8311 usa o caminho de áudio da Waveshare a 48 kHz; o aplicativo filtra e reduz para mono PCM 16 kHz antes de alimentar o WakeNet. A confirmação é um bip curto local e uma linha serial com a contagem.

A imagem `df10998` (1.206.144 bytes) compilou e foi gravada apenas no app0 com cópia de segurança do programa de voz. O modelo iniciou e informou `PATO WAKE READY wn10_pt_olaesp 512`; o microfone entregou amostras, verificado pelos picos de amplitude. Ainda falta a confirmação física da ativação e do alto-falante.

Protocolo: dizer «Olá, ESP» três vezes a cerca de 30 cm, com ao menos dois segundos de intervalo. Contar ativações e bipes. Testar fala comum separadamente para observar disparos indevidos. Este teste não reconhece «Oi, Pato» nem processa perguntas.


## Revisões de diagnóstico

- `df10998`: 0 ativações durante as tentativas do usuário; picos de entrada presentes.
- `fb038ab`: troca para o processamento de áudio AFE do ESP-SR. A serial confirmou inicialização do modelo e execução do autoteste de dois bipes, mas o usuário não ouviu o som mesmo após RESET. Não houve evento de reconhecimento na janela observada.
- `4b82020`: substitui o bip por uma indicação na tela, deixando o amplificador desativado. Azul significa escuta; verde por cerca de um segundo significa reconhecimento. Aplicação validada e gravada com backup cobrindo a área afetada. A serial confirmou inicialização e envio do azul à tela; o usuário confirmou que a tela ficou verde ao testar. A serial registrou uma ativação (`PATO WAKE DETECTED 1`), mudança para verde e retorno ao azul. O teste visual ficou instalado na placa. Repetibilidade, falsos disparos e reprodução de áudio ainda não foram validados nesta revisão.


## Janela de escuta guiada pela tela

Após «Olá, ESP», o verde indica que a janela de escuta está aberta. A pergunta pode começar sem esperar uma saudação. A detecção de fala local (WebRTC VAD no ESP-SR) encerra a janela após uma pausa: 160 ms de silêncio interno ao detector mais 640 ms da máquina de estados, antes de desenhar o azul. O início não deve encerrar pela pausa da própria palavra de ativação; há uma margem inicial de 220 ms. Sem fala nova, a janela dura no máximo 5 s; limite absoluto 15 s.

O build `70e61f8` passou nos testes automatizados de pausa, retomada, entrada sem fala, limite e transbordo do relógio. Foi gravado e o modo azul/escuta iniciou na placa. O usuário confirmou que o verde se manteve durante sua fala e voltou ao azul quando parou. Na janela monitorada, a serial confirmou ao menos duas sessões encerradas por pausa, ambas com início de fala registrado. Não foi medido o intervalo real desde a última sílaba. Não salva nem transmite áudio e não dá resposta falada.


## Olhos em repouso e em escuta

Referência visual aprovada: mesmos olhos ciano; no repouso, pálpebras discretamente mais baixas e pupilas ligeiramente para baixo; ao ouvir, pálpebras abrem de forma gradual e as pupilas sobem para a frente. Ambos os estados mantêm micro-olhadas e piscadas, com menos deslocamento na escuta. A pequena barra azul/verde conserva a checagem visual sem pintar a tela inteira. A tarefa de desenho não altera o fluxo de voz nem os tempos de pausa.

A versão `3d55b1f` passou na compilação do ESP32-P4 e nos testes automatizados de geometria dos olhos e estados de escuta. A mesma imagem foi gravada apenas na partição do aplicativo da Nano, com backup da versão anterior. A serial confirmou o início da animação (`PATO EYES ANIMATION STARTED`), o modelo de voz pronto e amostras do microfone. A transição visual e a naturalidade dos movimentos ainda aguardam teste presencial.

## Orientação e integração do carinho

O teste presencial anterior mostrou os olhos de lado. A correção usa o mesmo mapeamento paisagem do sketch de bancada aprovado, inclusive para a barra azul/verde. A entrada GPIO2 volta a distinguir aproximação de toque com os mesmos limiares da bancada. O toque mantém os olhos fechados com as pálpebras visíveis; ao soltar, abrem gradualmente. O carinho tem prioridade visual, sem desligar a escuta nem mudar o indicador. Wi-Fi, chamada ao LLM e reprodução de fala continuam evidências de testes separados, ainda não integrados neste aplicativo.

**Regra de evolução:** novas funções somam às já aprovadas. Antes de considerar uma revisão pronta, repetir na Nano o teste de proximidade, toque sustentado e soltura, piscadas e micro-olhadas nos dois estados, ativação por «Olá, ESP», barra verde durante a fala e retorno ao azul na pausa. Distinguir protótipos isolados de uma versão integrada. Não marcar como validado no hardware até testar.

O firmware `329c6d3` passou nos testes de lógica e na compilação do ESP32-P4. Gravado apenas na partição do aplicativo, com cópia de segurança da versão anterior. A serial confirmou inicialização dos olhos, do GPIO2 e da detecção local de voz, com amostras do microfone. Orientação, toque/soltura e ativação em conjunto aguardam retorno do teste presencial.

## Piloto offline: «Olá, Pato»

O teste mantém o visual em paisagem, a aproximação e o carinho, o indicador e a janela de escuta. Substitui apenas o gatilho fixo «Olá, ESP» por uma gramática local MultiNet7 (`mn7_en`) de frase única com fonemas aproximados de português brasileiro. É um experimento com modelo acústico de inglês, não um WakeNet treinado em português; medir acertos, falsos disparos e continuidade da fala. Nenhum áudio é persistido ou enviado. Versão anterior com «Olá, ESP» preservada para voltar se necessário. Protocolo: cinco ativações com «Olá, Pato», três falas sem a frase, uma pergunta sem pausa e um toque sustentado durante a escuta.

Luiz aprovou na bancada a integração dos olhos em paisagem e do carinho, e pediu para preservar o narizinho discreto sob os olhos (azul em repouso, verde na escuta). O piloto `fa4e4dd` compilou e foi gravado na Nano, com cópia anterior preservada. A serial confirmou a inicialização do MultiNet7 configurado para «Olá, Pato», olhos, GPIO2 e entrada de microfone. A taxa de reconhecimento da frase na bancada ainda não foi validada.

Luiz testou «Olá, Pato» e não obteve reconhecimento. Não houve disparo na janela serial observada; o microfone entregava amostras e o modelo iniciou. A tentativa com fonemas aproximados ficou preservada nos commits `573d153` e `fa4e4dd`. A Nano voltou à imagem aprovada `329c6d3` com «Olá, ESP»; a serial confirmou inicialização do WakeNet, da animação e do GPIO2. Para retomar «Olá, Pato», priorizar um modelo dedicado em português e verificar acertos e falsos disparos sem remover os comportamentos aprovados.

Luiz confirmou na bancada que «Olá, ESP» voltou a funcionar após a restauração. Esta é a ativação estável até um novo teste dedicado de «Olá, Pato».

## Captura para transcrição

Checkpoint offline: após «Olá, ESP», a mesma janela aprovada guarda PCM mono 16 kHz em RAM por até 15 s (480.000 bytes). Inclui o quadro do disparo, descarta se não houver fala nova e limpa o buffer no fim. O primeiro teste só imprime a quantidade de amostras, nunca conteúdo de áudio. Não há rede, credenciais, arquivo de gravação nem transcrição mockada como resultado. O teste com voz real e a exibição da transcrição dependem de integrar o serviço autorizado. A animação e o carinho continuam ativos.

### Piloto integrado na Nano

O build `42cb535` passou nos testes de escuta, toque, WAV e paginação. Foi gravado apenas na partição do aplicativo, com retorno ao firmware aprovado disponível. A Nano inicializou o WakeNet, olhos e toque e se conectou ao Wi-Fi. Depois da ativação, envia no máximo um trecho de 15 s com fala detectada para a API de transcrição do OpenRouter por HTTPS, em português e com seleção de rota sem retenção solicitada; nenhuma requisição no caso de ativação sem fala. O texto usa a área acima dos olhos, com acentos e paginação. Credenciais de bancada ficam em RAM; o notebook só configurou e alimentou a Nano. A resposta da API e o que efetivamente aparece na tela aguardam a primeira fala confirmada no teste.

O primeiro teste presencial exibiu a transcrição, mas o usuário viu o texto espelhado. A correção inverte a ordem de transmissão de cada linha de texto, sem alterar a orientação dos olhos, do toque ou do indicador. A legibilidade precisa ser conferida de novo na tela física.

A imagem da correção passou nos testes automatizados, foi gravada na Nano e inicializou olhos, toque e «Olá, ESP». O Wi-Fi reconectou. A leitura da frase corrigida e a correspondência com o que foi falado aguardam confirmação presencial.

Após nova falha presencial, um teste de API com fala inteiramente sintética reproduziu HTTP 404 no modelo anterior: não havia rota compatível com retenção zero. O mesmo teste com `openai/whisper-large-v3-turbo` retornou HTTP 200 com transcrição não vazia. A troca de modelo mantém `zdr` e `data_collection: deny`, sem alteração na configuração de privacidade da conta. O resultado da troca na Nano ainda precisa de novo teste presencial.

A versão com a rota Whisper foi compilada, gravada apenas na partição do aplicativo e verificada. Na Nano houve inicialização de «Olá, ESP», olhos e toque, seguida de conexão ao Wi-Fi. O reconhecimento real na tela, incluindo a correção do espelhamento, está pendente de novo teste presencial.

Luiz confirmou no teste presencial com a nova rota que o texto ficou certo na tela. Caso curto aprovado de ponta a ponta: ativação, envio pela Nano e exibição legível. Fala contínua sem esperar o indicativo verde, turno sem fala e paginação longa são casos separados ainda não verificados na placa.

## Conversa: Whisper → DeepSeek → tela

O teste mantém «Olá, ESP», o toque de carinho, os olhos e o narizinho de escuta. Whisper continua transcrevendo no OpenRouter. O texto não vazio segue em uma nova chamada, sem áudio, com o alias `~deepseek/deepseek-flash-latest`. Não há histórico, ferramentas ou fala sintetizada. A tela mantém «Ouvi» para conferência e acrescenta «Pato»; em falha do segundo serviço, a transcrição continua visível. As duas rotas exigem retenção zero e não há fallback que relaxe essa condição. A fala só sai da Nano quando há um turno de voz detectado. Não registrar áudio, segredos nem conteúdo de conversa no Git ou na serial.

O alias respondeu a uma pergunta sintética com HTTP 200, resolvendo para `deepseek/deepseek-v4.1-flash-1017`, mantendo a seleção de retenção zero. A imagem `58f9db3` passou na compilação e nos testes, foi gravada e iniciou olhos, toque e «Olá, ESP». Wi-Fi da Nano reconectado. O fluxo com fala real e resposta na tela aguarda a primeira tentativa presencial. Nenhum conteúdo da conversa entra nos logs.

No primeiro turno de voz presencial observado pela serial, a Nano detectou a ativação, capturou 53.760 amostras (3,36 s a 16 kHz), encerrou na pausa e recebeu `PATO STT HTTP 200` e `PATO CHAT HTTP 200`. A serial não expõe o conteúdo enviado ou recebido. A leitura da resposta e a avaliação de sua correção ainda aguardam confirmação visual.

Luiz confirmou que o teste da resposta na tela funcionou. Mantém-se a imagem aprovada como base. Para a próxima etapa, duas opções: TTS local para tocar a resposta dinâmica ou gerar áudio via OpenRouter e reproduzi-lo na Nano. O [sanoTTS](https://github.com/Ampixa/sanoTTS) oferece voz pt-BR, mas o [porte P4 de referência](https://github.com/nnn112358/SanoTTS-jp-Tab5) demonstra japonês, não pt-BR nesta placa. Antes de integrar, validar voz, tempo para primeiro áudio, memória e impacto em olhos/toque. O runtime tem licença MIT e o G2P eSpeak NG usado pelo upstream é GPLv3; avaliar a separação ou alternativa de G2P antes de incorporar ao firmware público. Nenhum TTS novo foi gravado nesta etapa.
