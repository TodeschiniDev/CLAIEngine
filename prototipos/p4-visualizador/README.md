# Protótipo 4: visualizador de fases (descartável)

Junta a simulação do protótipo 2 (Jolt, Lua, entradas, replay) com a imagem do protótipo 3 (SDL3, lavapipe). Código copiado deles e adaptado; os dois ficam intactos.

Antes da primeira vez, na raiz do projeto: `python ferramentas\baixar.py`.

No Prompt de Comando (cmd), dentro desta pasta:
- Compilar e testar: `.\compilar.bat` (mostra "8 ok" ou só as falhas).
- Abrir: `.\jogar.bat`. WASD anda com o herói (azul), Espaço pula, Q/E gira a câmera, roda do mouse aproxima, P pausa, R recomeça, F12 foto, Esc fecha.
- Editar `jogo/fase.lua` ou `jogo/comportamentos.lua` com a janela aberta: a fase recomeça sozinha. Erro na fase mantém a anterior e avisa.
- Conversa (porta 7777) igual à do protótipo 2, mais `foto <nome>`: grava o que a janela mostra em `fotos_tiradas/`.
