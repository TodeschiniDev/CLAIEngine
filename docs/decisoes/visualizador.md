# Visualizador de fases

Provado no protótipo 4 (11/11/2026, `prototipos/p4-visualizador/`), que junta a simulação do protótipo 2 com a imagem do protótipo 3.

- O dono vê a fase na física de verdade: chão, caixas e esferas com rotação e cor (`cor = { r, g, b }` na fase; o chão é um objeto). A imagem só lê o mundo; não muda a partida (`cena.cpp`). Custo: baixo.
- O dono joga: WASD anda com o herói em relação à câmera, Espaço pula. As teclas viram entradas na mesma fila do multijogador, então a partida do dono pode ser gravada e reproduzida. Câmera: Q/E gira, roda do mouse aproxima. P pausa, R recomeça, F12 foto. Custo: baixo.
- Editar `fase.lua` ou `comportamentos.lua` com a janela aberta recomeça a fase sozinho; erro na fase mantém a anterior e avisa. Custo: baixo.
- A conversa funciona com a janela aberta (porta 7777), mais o comando `foto <nome>`: o Claude vê o que o dono vê, sem pedir captura de tela. Custo: baixo.
- Prova: foto da fase no passo 300 (física + Lua + desenho) idêntica pixel a pixel no PC do dono, no Windows e no Linux do GitHub.
- Limites conhecidos: tecla segurada gera uma entrada por passo (replay cresce rápido; na engine, gravar só mudanças); a recarga recomeça a fase do zero (não preserva onde o jogo estava).
