# Proposta: mostrar um desenho por tempo limitado

A primeira ação de hardware proposta pelo Luiz é um desenho temporário em vez de um cartão de texto. Uma só ferramenta, `mostrar_desenho`, recebe uma duração inteira de 1 a 10 segundos e um de dois formatos: ícone conhecido ou composição de formas básicas. O modelo escolhe os parâmetros; a Nano valida e desenha sem executar código externo. Os ícones ficam no firmware e as formas usam coordenadas lógicas entre 0 e 100. Cores vêm de um catálogo pequeno. Um limite de formas e vértices deve prevenir pedidos que atrasem a renderização.

Exemplo de pedido: “Mostre um sol amarelo na tela por quatro segundos.”
```json
{"duracao_s":4,"desenho":{"tipo":"icone","nome":"sol","cor":"amarelo"}}
```

A camada da tela deve continuar ouvindo o resto do robô normalmente e restaurar os olhos quando o temporizador local expirar, sem depender de nova resposta do modelo. Testar limite de 1 e 10 s, parâmetros inválidos, restauração dos olhos e conversa comum. A proposta não depende de geração de fotos, download externo ou alteração das rodas e da voz. Ainda não implementada.

A ação de texto foi testada apenas em software. O instalador rejeitou sua imagem na verificação antes da gravação, e ela foi deixada de lado quando o primeiro teste mudou para desenho. Permanece o firmware Luna/Kokoro em sequência que já passou no teste físico.