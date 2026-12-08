# Primeiro jogo: Faroleiros

Escolhido pelo dono em 11/11/2026 entre quatro ideias. Puxou as peças da engine na ordem certa (regra: algo só entra na engine quando um jogo precisa). Os quatro marcos foram entregues em 12/11/2026, com a engine `v0.5`. O passo a passo de cada entrega está no git; aqui fica o que vale hoje.

## O jogo (decisões do dono)
- Dois faroleiros numa ilhota durante uma noite. Sombras saem do mar e andam até o farol para apagar a luz. Os jogadores carregam barris de óleo para manter o farol aceso e espantam as sombras com lanternas. O dia nasce: fim.
- Tom: melancólico. Solidão, mar escuro, névoa, quase silêncio (pedido do dono: sons bem baixos). Tenso, sem sustos.
- Visual: formas simples, quase tudo escuro; a luz do farol e das lanternas faz o clima. Arte e sons gerados por script.
- A dois na mesma tela (teclado e controle) ou sozinho (pedido do dono). Rede pela Steam: descartada em 07/12/2026 (a engine passou a ser para um jogador).
- Óleo zerado: 0,5 s para despejar um barril antes da derrota. Não é chance de reagir: é para "vencer no último instante", como o pulo logo depois da beirada.
- O dono achou fácil no marco 3 e passou a regular a dificuldade ele mesmo, pelo `jogo/ajustes.lua`.

## Organização (custo: médio)
- Repositório próprio (`TodeschiniDev/Faroleiros`, privado), com a engine como submódulo git preso a uma versão marcada. Atualizar a engine no jogo é uma decisão consciente. Os testes do jogo no GitHub leem a engine por chave só de leitura (autorizada pelo dono).
- Números do jogo em `jogo/ajustes.lua` (do dono); os testes usam `testes/ajustes.lua`, com números fixos.

## Como está (regras em `jogo/comportamentos.lua`, números nos ajustes)
- Noite de 10 min com barra; no último minuto o céu clareia; amanhecer é vitória.
- Óleo na lâmpada: baixa sozinho, cada sombra que chega bebe, barril despejado perto do farol enche; o barril vazio volta ao depósito e demora para encher. Sem óleo, feixe e lâmpada enfraquecem e apagam.
- Sombras: nascem no mar em levas que crescem ao longo da noite, com calmaria no meio; seguem o mapa de caminhos até o farol e contornam caixotes e barris.
- Lanterna: bolinha acesa ao lado do faroleiro e disco de luz de borda nítida no chão, do tamanho exato da zona que espanta (o dono notou que sem isso a regra não fazia sentido). Dentro do disco a sombra foge e ganha medo; com medo demais se desfaz. Fora, o medo passa 4 vezes mais devagar.
- Feixe do farol atordoa (decisão do dono): a sombra para enquanto o feixe passa por ela e mais `FAROL_ATORDOA` segundos; sem óleo, não atordoa. Não desfaz, para a lanterna continuar necessária.
- Feixe do farol: inclinação e abertura nos ajustes, para alcançar perto da ilha. É um cone redondo: alargar para perto alarga para os lados. Feixe fino e alto pede mudança pequena no shader da engine.
- Menu inicial (Sozinho / Dois faroleiros), pausa e fim; textos em pt e en. Sozinho: levas menores e mais espaçadas, e o faroleiro amarelo obedece ao teclado e ao controle.

## Ficou de fora ou para depois
- "Empurrar caixotes para fechar caminhos" (ideia original): não entrou. As sombras contornam os caixotes; fechar de verdade pede mapa de caminhos que se atualiza (ver `navegacao.md`).
- Pedido do dono, sem pressa: névoa com o feixe do farol visível no ar (hoje só aparece onde bate).
- Próximo passo escolhido pelo dono (07/12/2026): segundo jogo, de ação em terceira pessoa em mundo aberto; ver `COBERTURA.md`, fase 2. O Faroleiros fica como está (sem rede).
