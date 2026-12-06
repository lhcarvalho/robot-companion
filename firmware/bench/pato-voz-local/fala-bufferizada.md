# Fala preparada antes da reprodução

Luiz ouviu menos eco após habilitar a limpeza automática de TX, mas ainda ouviu eco. O segundo teste mantém essa limpeza e altera só o momento de reprodução: o sintetizador gera toda a resposta antes de habilitar o alto-falante. O PCM mono de 48 kHz, já convertido no caminho original, é acumulado em PSRAM (limite de 32 s) e enviado numa escrita contínua ao I²S. Isso elimina a dependência do tempo de geração entre blocos, sem alterar parâmetros do eSpeak, nível do codec, captação ou renderização. Se faltar memória ou ocorrer falha, permanece a resposta na tela.

No teste de software, a saída recebeu exatamente os bytes esperados, uma única vez e só depois de terminar a síntese. Também foram cobertos estouro de capacidade, falha de síntese, indisponibilidade de memória e escrita parcial. A imagem de bancada ocupa 3.249.744 bytes e cabe em app0. Qualidade acústica depende de reteste na Nano; esta mudança ainda não identifica conclusivamente a origem do eco restante.

O áudio fica temporariamente na RAM. Logs registram duração, não frases nem amostras. Não publicar a imagem integrada nem credenciais neste repositório.
