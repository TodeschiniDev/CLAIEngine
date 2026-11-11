# CLAIEngine (engine)

Biblioteca `claie`, montada a partir dos protótipos 1 a 4. Código por assunto: `src/simulacao/` (determinístico: matemática, física, Lua, replay), `src/imagem/` (só lê o mundo), `src/aplicacao/` (janela, conversa, recarga).

- Testes: `.\compilar.bat` (Prompt de Comando) ou `sh compilar.sh`. Antes, uma vez, na raiz: `python ferramentas\baixar.py`.
- Modos dos testes: `--impressao`, `--medir`, `--diferencas`, `--atualizar-fotos`, `--gravar-exemplo`.
- Num jogo: submódulo do repositório CLAIEngine preso a uma versão (`v0.1`...), `add_subdirectory(motor/engine)` e `target_link_libraries(jogo PRIVATE claie)`. O `main` do jogo preenche `ConfigJogo` e chama `executar()`.
