# CLAIEngine (engine)

Biblioteca `claie`, montada a partir dos protótipos 1 a 4. Código por assunto: `src/simulation/` (determinístico: matemática, física, Lua, replay), `src/graphics/` (só lê o mundo: cena, luz, texto na tela, personagens animados), `src/audio/` (sons gerados), `src/app/` (janela, menus, conversa, recarga). Nomes do código em inglês desde 07/12/2026 (glossário em `docs/decisoes/nomes-em-ingles.md`).

- Testes: `.\build.bat` (Prompt de Comando) ou `sh build.sh`. Antes, uma vez, na raiz: `python tools\download.py`.
- Ferramentas: `asset_info <arquivo.fbx>` (o que tem no FBX) e `vitrine ruas|modelo` (fotos sem janela para o modelador, `docs/pedidos/ENG-01.md`), em `build/Release/`.
- Modos dos testes: `--fingerprint`, `--measure`, `--differences`, `--update-photos`, `--record-example`.
- Num jogo: submódulo do repositório CLAIEngine preso a uma versão (`v0.6`...), `add_subdirectory(claiengine/engine)` e `target_link_libraries(game PRIVATE claie)`. O `main` do jogo preenche `GameConfig` e chama `run()`. A pasta do jogo tem `level.lua`, `behaviors.lua` e, opcional, `tuning.lua`.
