# Protótipo 3: imagem (descartável)

Testa: fotos de teste iguais em qualquer placa de vídeo (placa simulada, lavapipe), leitura de modelo 3D glTF, comparação com fotos de referência e recarregar modelo e shaders sem fechar.

Antes da primeira vez, na raiz do projeto: `python ferramentas\baixar.py` (SDL3, glslang e lavapipe, com conferência).

No Prompt de Comando (cmd), dentro desta pasta:
- Compilar e testar: `.\compilar.bat` (mostra "9 ok" ou só as falhas).
- Ver o robô: `.\jogar.bat` (janela; placa de verdade). F12 salva foto, Esc fecha.
- Foto de teste: `build\Release\jogo.exe --foto saida.png 0.5` (o número gira o robô).
- Mudança de imagem de propósito: `build\Release\testes.exe --atualizar-fotos` regrava `fotos/`.

Modelo em `jogo/robo.gltf`, gerado por `ferramentas/gerar_modelo.py`. Shaders em `shaders/`. Só `src/video.cpp` vê o SDL.
