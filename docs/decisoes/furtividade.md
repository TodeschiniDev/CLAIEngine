# Jogador furtivo (passo B da Fatia1, 10/12/2026, `v0.9.34` e `v0.9.35`)

## Divisão engine × jogo
- **Engine:** teclas novas viram comandos; a escolha de animação conhece postura e pose; a visão aceita um alvo mais baixo. Nenhuma regra de jogo.
  - Teclado (dono, `v0.9.35`): as teclas andam e Shift esquerdo segurado corre. `controls { walk = 0.45 }` na fase diz o tamanho do `move` sem Shift (sem `controls{}`, sempre 1, como antes). C = `crouch`; clique esquerdo = `attack`. Controle: alavanca pouco empurrada anda; B/bola = `crouch`, RB = `attack`.
  - Valor `stance` (texto) no objeto: as animações `<postura>_<estado>` vêm primeiro (`crouch_idle`, `armed_crouch_walk`); sem o clipe, a normal.
  - Valor `pose` (texto): toca aquele clipe uma vez e fica no fim (soldado caído). Clipes de pose vão em `poses = { down = "..." }` no `archetype{}` (qualquer nome; `animations` segue com a lista fechada, contra erro de digitação).
  - `indicator { fill = "<valor>" }`: uma bolinha cresce com esse valor (0 a 1; 0 some) dentro de um globo de pontinhos do tamanho da cheia (dono, `v0.9.36`: dá para ver quanto falta); sem o valor, cheia.
  - `game.sight(..., stature)`: 1 = o alvo inteiro; 0,5 = como se tivesse metade da altura (agachado: a mureta de 0,88 m esconde).
- **Jogo (`behaviors.lua` da Fatia1):**
  - Barulho pelo jeito de andar (não pela velocidade): andando, ouvido a 2 m; correndo (Shift ou alavanca no fim), a 8 m; agachado, nada.
  - Agachado também em campo aberto (`v0.9.36`): visto de 60% da distância e percebido na metade da rapidez.
  - Todos esses números no painel Ajustes do jogo (`ajustes-no-editor.md`).
  - Perceber leva tempo (dono, `v0.9.35`): de 0 a 1 em 1,5 s + 0,12 s por metro vendo o jogador inteiro (7 m: 2,3 s); amarelo na metade (vai olhar), vermelho no fim. A bolinha cresce branca enquanto percebe e amarela rumo ao vermelho; som grave ao ficar amarelo, agudo ao ficar vermelho.
  - Agachar (C) liga e desliga `stance = "crouch"` e `stature = 0.5`; pular levanta.
  - Golpe (clique): soldado a até 1,6 m, sem estar em alerta, com o jogador atrás dele (mais de ~105° de onde olha). Ele fica caído (`down`, pose `down`) e não acorda.
  - Soldado que vê um caído (ainda não achado): ele e os que estiverem a 30 m procuram em volta (laranja). Esbarrar agora é a menos de 0,9 m (antes 1,5), para dar para chegar por trás.
- Custo de voltar: baixo.

## Ainda não
- O caído continua com o corpo de pé na física (atrapalha a passagem, e esconde atrás dele como uma pessoa). Trocar o corpo exige criar/destruir pela engine: quando atrapalhar.
- Sem animação de agachar desarmado (fica em pé visualmente); distrair (jogar objeto) e encostar na cobertura: depois, se fizerem falta.
