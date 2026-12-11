# Soldados e percepção (fatia de infiltração, passo A)

Decidido em 10/12/2026 (dono: "começar o passo A", jogabilidade antes do visual).

## Divisão engine × jogo
- **Engine (C++):** guarda as rotas, faz um soldado por rota e responde "quanto ele vê?". Nada de regra de jogo.
  - Rotas desenhadas no editor (ferramenta **Patrulha**, tecla 5), um arquivo por rota: `game/patrols/<nome>.patrol` (texto: `point x z [wait s]`). Entram na impressão da fase.
  - `patrols { archetype, behavior, height, radius }` na fase: cada rota ganha um personagem com o nome dela, no primeiro ponto. Rota nova, mudada ou apagada no editor muda o soldado na hora (sem recomeçar).
  - `game.patrol(eu)`: os pontos da rota. `game.sight(eu, alvo, alcance, ângulo, dx, dz)`: 0 a 1, cabeça e peito do alvo dentro do cone e do alcance, com um raio da física para cada (parede, chão e peças bloqueiam; mureta esconde só o peito). Determinístico como a física.
  - `indicator { value, height, colors }`: bolinha sobre a cabeça pela cor do valor (o estado do soldado). Valor `facing` (radianos): para onde o boneco parado olha.
- **Jogo (Lua, `behaviors.lua` da Fatia1):** o cérebro do soldado, com os números no topo do arquivo.
  - Estados no valor `alert`: 0 patrulha, 1 desconfiado (amarelo, vai olhar), 2 alerta (vermelho, persegue até 8 m e chama quem estiver a 30 m), 3 procura (laranja, 15 s em volta do último lugar, depois volta à rota).
  - Desconfiança de 0 a 1: sobe vendo (perto quase na hora, a 20 m uns 2 s), desce em 6 s sem ver. Ouve o jogador dentro do valor `noise` dele (correndo 8 m, devagar 2 m).
- Custo de voltar: baixo (arquivos novos; o resto da engine não depende deles).

## Ainda não (próximos)
- **A2:** mapa de caminhos na cidade (hoje o soldado anda em linha reta: perseguindo, pode travar numa parede).
- Atirar (passo D), luz e escuro na visão (passo E), agachar e andar devagar (passo B).
