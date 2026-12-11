# Visão do jogo: infiltração e bases (dono, 11/12/2026)

Jogo de infiltração no estilo das bases avançadas (FOB) do Metal Gear Solid V, sem jogador contra jogador no começo (porta aberta).

- **Ciclo:** o jogador alcança faixas de recursos; com cada faixa monta uma base maior (mais soldados, soldados melhores, equipamentos, armas, tecnologias). Montar a base parece com o editor da engine, com limites.
- **Base = dados de montagem.** Invadir a base de outro = o jogo de quem invade monta essa base a partir de um arquivo. A engine já guarda a fase em texto (`placed.lua`, patrulhas) e é determinística (o dono da base pode assistir à invasão depois, como replay).
- **Recomendações aceitas pelo dono:**
  - Começar sem rede: o ciclo inteiro offline, e a base de outro chega como arquivo (trocado à mão). Depois, um servidor só guarda os arquivos.
  - Base trocada em formato só de dados (não Lua: carregar Lua de outra pessoa é rodar código dela).
  - Conferir as regras ao carregar (orçamento, limites): o arquivo pode ser editado à mão.
  - Construtor feito já pensando no jogador, ficando mais fácil aos poucos, com o uso.
- **Trapaça:** criptografar o arquivo só atrasa quem quer trapacear (a chave fica dentro do jogo). O que funciona: conferir as regras ao carregar (já) e, com servidor, ele mesmo conferir e assinar a base (depois). Até lá, sem esforço em criptografia.
- **Em aberto (dono):**
  - Como o jogador ganha recursos.
  - O que o dono da base ganha ou perde numa invasão. Ideias dele: desafio como Super Mario Maker (a boa base é o objetivo) ou ganhar quando o invasor falha, em vez de perder quando é invadido.
