# Protótipo 5: mundo em pedaços

Ilha de 2 × 2 km gerada por regras, em pedaços de 64 m carregados em volta do jogador; personagem (cápsula de 1,8 m) com câmera no ombro; árvores e pedras espalhadas; robô que atravessa a ilha sozinho. Usa a engine deste repositório (`engine/`); o jogo é só `game/level.lua` e `game/behaviors.lua`.

- Compilar e testar (Prompt de Comando, nesta pasta): `cmake -S . -B build` uma vez, depois `cmake --build build --config Release` e `build\Release\tests.exe` (3 testes).
- Jogar: `.\jogar.bat`. WASD anda, Espaço pula, mouse gira a câmera, roda aproxima, F3 mostra as medições, Esc pausa.
- Medir: `.\jogar.bat --robot` — o robô atravessa a ilha (cerca de 7 minutos) e no fim escreve no Prompt de Comando os quadros por segundo, o pior quadro e quantos passaram de 33 ms.
- Travessia sem tela: `build\Release\tests.exe --cross` (tempo de simulação por passo, pedaços, corpos).
- Arte final (opcional): ponha `tree.glb` e `rock.glb` em `assets/` (não vai para o git). Sem eles, fica a blocagem.
