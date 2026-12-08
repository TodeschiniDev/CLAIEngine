# Visualizador de fases

Provado no protótipo 4 (11/11/2026, `prototipos/p4-visualizador/`), que junta a simulação do protótipo 2 com a imagem do protótipo 3.

- O dono vê a fase na física de verdade: chão, caixas e esferas com rotação e cor (`color = { r, g, b }` na fase; o chão é um objeto). A imagem só lê o mundo; não muda a partida (`scene.cpp`). Custo: baixo.
- O dono joga: WASD anda com o herói em relação à câmera, Espaço pula. As teclas viram entradas na mesma fila do multijogador, então a partida do dono pode ser gravada e reproduzida. Câmera: Q/E gira, roda do mouse aproxima. P pausa, R recomeça, F12 foto. Custo: baixo.
- Editar `level.lua` ou `behaviors.lua` com a janela aberta recomeça a fase sozinho; erro na fase mantém a anterior e avisa. Custo: baixo.
- A conversa funciona com a janela aberta (porta 7777), mais o comando `photo <name>`: o Claude vê o que o dono vê, sem pedir captura de tela. Custo: baixo.
- Prova: foto da fase no passo 300 (física + Lua + desenho) idêntica pixel a pixel no PC do dono, no Windows e no Linux do GitHub.
- Limites conhecidos: tecla segurada gera uma entrada por passo (replay cresce rápido; na engine, gravar só mudanças); a recarga recomeça a fase do zero (não preserva onde o jogo estava).
- Na engine (11/11/2026): dois jogadores na mesma tela. Jogador 1 no teclado (WASD, Espaço); jogador 2 no controle (alavanca esquerda, A) ou, sem controle, setas e Enter. Cada um entra na fila com seu número.
- Luzes (engine): `environment{}` (céu, névoa, luz geral), `light{}` (presa a objeto ou fixa, até 8) e `beacon{}` (feixe girando pelo passo). Só apresentação; sem elas a imagem é igual à de antes.

## Ajustes e menus (12/11/2026, marco 4 do Faroleiros)
- **ajustes.lua** (pedido do dono, para testar sem pedir mudanças ao Claude): arquivo opcional do jogo com `tuning { NOME = value }`, um número por linha e comentário em português. Os comportamentos leem com `game.tuning("NOME")` (nome errado é erro que explica). Carrega antes dos outros arquivos; a janela vigia o arquivo e recomeça ao salvar, mantendo a escolha do menu inicial. Entra na impressão da fase: um replay sabe se os ajustes mudaram. Painel com controles deslizantes dentro do jogo ficou para depois (custo alto para pouco ganho agora).
- **Menus** (`menu.cpp`, sem SDL, testável): início pelo `start_menu { title, options = { { text, command } } }` da fase (a escolha vira comando do jogador 0 no passo 0, como toda entrada); pausa com P, Esc ou Start (Continuar, Recomeçar, Sair); fim quando o jogo chama `game.finish(key)` (Jogar de novo, Sair). Navegação por setas/W/S, direcional ou alavanca; confirma com Enter/Espaço/A. Esc deixou de fechar a janela (fecha pelo menu ou pelo X).
- Conversa: `overlay` descreve o menu aberto; `menu <n>` escolhe a opção n.
- Textos por chave e idioma (`strings{}`), com os dos menus da engine já em pt e en; falta no idioma cai no pt, depois na própria chave.
- `change_environment{}` muda céu, névoa e luz entre dois instantes (amanhecer).
