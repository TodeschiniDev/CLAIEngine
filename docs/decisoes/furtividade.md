# Jogador furtivo (passo B da Fatia1, 10/12/2026, `v0.9.34`)

## Divisão engine × jogo
- **Engine:** teclas novas viram comandos; a escolha de animação conhece postura e pose; a visão aceita um alvo mais baixo. Nenhuma regra de jogo.
  - Teclado: Shift esquerdo segurado = andar devagar (o `move` sai com 35% do tamanho, como a alavanca empurrada pouco); C = `crouch`; clique esquerdo = `attack`. Controle: B/bola = `crouch`, RB = `attack` (andar devagar = alavanca pouco empurrada).
  - Valor `stance` (texto) no objeto: as animações `<postura>_<estado>` vêm primeiro (`crouch_idle`, `armed_crouch_walk`); sem o clipe, a normal.
  - Valor `pose` (texto): toca aquele clipe uma vez e fica no fim (soldado caído). Clipes de pose vão em `poses = { down = "..." }` no `archetype{}` (qualquer nome; `animations` segue com a lista fechada, contra erro de digitação).
  - `game.sight(..., stature)`: 1 = o alvo inteiro; 0,5 = como se tivesse metade da altura (agachado: a mureta de 0,88 m esconde).
- **Jogo (`behaviors.lua` da Fatia1):**
  - Barulho só acima de 2,5 m/s: andar devagar e agachado (2 m/s) não fazem barulho; correndo, 8 m.
  - Agachar (C) liga e desliga `stance = "crouch"` e `stature = 0.5`; pular levanta.
  - Golpe (clique): soldado a até 1,6 m, sem estar em alerta, com o jogador atrás dele (mais de ~105° de onde olha). Ele fica caído (`down`, pose `down`) e não acorda.
  - Soldado que vê um caído (ainda não achado): ele e os que estiverem a 30 m procuram em volta (laranja). Esbarrar agora é a menos de 0,9 m (antes 1,5), para dar para chegar por trás.
- Custo de voltar: baixo.

## Ainda não
- O caído continua com o corpo de pé na física (atrapalha a passagem, e esconde atrás dele como uma pessoa). Trocar o corpo exige criar/destruir pela engine: quando atrapalhar.
- Sem animação de agachar desarmado (fica em pé visualmente); distrair (jogar objeto) e encostar na cobertura: depois, se fizerem falta.
