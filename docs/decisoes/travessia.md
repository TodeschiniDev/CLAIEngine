# Travessia: pular barreira, passar pela janela (11/12/2026, `v0.9.39`)

Pedido do dono: usar as animações do pacote Ultimate Traversal (inbox) que servem à infiltração; escolheu começar por barreira e janela.

- **Esqueleto do Unreal** (pelvis, spine_01, upperarm_l...): a engine o reconhece como os da Mixamo e da Unity (`humanoid.cpp`); as animações passam para o boneco do jogo como as outras (sem deslocamento: o corpo é movido pelo jogo).
- **A engine dá duas peças pequenas**, o resto é do jogo (Lua):
  - `game.ray(self, x1, y1, z1, x2, y2, z2)`: a primeira coisa no caminho (fora o próprio), com o nome e o arquétipo.
  - `game.solid(self, false)`: o corpo atravessa tudo (camada fantasma da física; raios ainda o acham, então os soldados continuam vendo); `true` volta.
- **Fatia1** (`behaviors.lua`): pular de frente para uma peça com "Barrier" no nome passa por cima; com "Window", passa pela janela; outra coisa, pulo normal. Precisa haver chão e espaço do outro lado. O corpo segue o caminho do quadril medido no clipe (`asset_info --trajeto`), esticado para o meio do pulo cair no meio da peça; fuzil guardado durante; faz barulho de andar. Alcance no painel (`CROSS_REACH`).
- **Controle volta cedo** (dono, `v0.9.40`: a barreira demorava): o controle volta quando os pés tocam o chão (o fim do clipe é só ficar de pé), e tudo anda `CROSS_SPEED` vezes mais rápido (1,3; painel). A engine toca a pose na rapidez do valor `pose_rate`.
- **Janela quebrada** (dono, `v0.9.41`): janela inteira = clique quebra o vidro com o cotovelo (Window_BreakGlass; fica deste lado) e pulo mergulha por ela (Window_BustThrough_FeetFirst); quebrada (valor `broken` na peça) = pulo passa (ClimbThrough). Vidro quebrando: barulho `NOISE_GLASS` (15 m, painel) por meio segundo. A peça vira `<arquétipo>_Broken` por `game.swap` (engine: troca modelo e colisão só na partida; aceita só arquétipo da fase ou peça de kit com colisão já feita, senão nada muda). O modelo quebrado foi pedido (REQ-04); até chegar, o vidro continua aparecendo e bloqueando a visão.
- **Clipes** em `assets/player/traversal/` (`vault.fbx` = Fence_91cm_JumpOver, `window.fbx` = Window_ClimbThrough), `poses{}` do herói.
- Custo de voltar: baixo. Outras travessias (muro alto, escada, porta) reaproveitam o mesmo jeito: um clipe, o trajeto medido e a regra de qual peça.
