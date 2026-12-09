# Protótipo 5: mundo em pedaços

Ilha de 2 × 2 km gerada por regras, em pedaços de 64 m carregados em volta do jogador; personagem (cápsula de 1,8 m) com câmera no ombro; árvores e pedras espalhadas; robô que atravessa a ilha sozinho. Usa a engine deste repositório (`engine/`); o jogo é só `game/level.lua` e `game/behaviors.lua`.

- Compilar e testar (Prompt de Comando, nesta pasta): `.\compilar.bat` (3 testes).
- Jogar: `.\jogar.bat`. WASD ou analógico anda, Espaço pula, mouse ou analógico direito gira a câmera, roda aproxima, F ou quadrado guarda e saca o rifle, F3 mostra as medições, Esc pausa.
- Editor: Tab liga e desliga (o jogo para). Voar: segure o botão direito e mire com o mouse, W vai para onde mira (S volta, A/D para os lados), Espaço sobe e Shift desce, roda aproxima; clique escolhe um objeto colocado pelo editor e arrastar o move; Q/E gira, Delete apaga, Ctrl+Z / Ctrl+Y desfaz e refaz. O painel coloca o arquétipo escolhido no centro da tela, mostra os números do objeto e os da aparência dos arquétipos (ex.: a pegada do rifle, vista na hora). Tudo é salvo sozinho em `game/placed.lua`.
- Medir: `.\jogar.bat --robot` — o robô atravessa a ilha (cerca de 7 minutos) e no fim escreve no Prompt de Comando os quadros por segundo, o pior quadro e quantos passaram de 33 ms.
- Travessia sem tela: `build\Release\tests.exe --cross` (tempo de simulação por passo, pedaços, corpos).
- Arte final (opcional): ponha `tree.glb` e `rock.glb` em `assets/` (não vai para o git). Sem eles, fica a blocagem.
- Jogador do dono (08/12/2026): `assets/player/` (`ybot.fbx` = `Y Bot.fbx` da Mixamo, o jogador em uso, para testar; `player.fbx` = `SK_Player.fbx` do Tripo, `player_albedo.jpg`, clipes `idle/walk/run/jump.fbx` e outros) e `assets/weapons/` (`rifle.fbx` etc. e `palette.png`), copiados da `inbox/` com nomes em inglês. Sem eles, o jogador fica cápsula. O rifle vai nas duas mãos (`hold.support`, a esquerda no guarda-mão por `hold.support_at`); armado, o corpo inteiro usa os clipes do Pro Rifle Pack (`assets/player/rifle/`). F (teclado) ou quadrado (controle) guarda e saca. Ajuste fino em `game/level.lua` (`hold = { x, y, z, turn_x, turn_y, turn_z }`).
