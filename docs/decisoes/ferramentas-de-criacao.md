# Creation-only tools (owner, 17/12/2026)

- Rule: anything only for making the game (editor, test keys, readouts) never reaches the shipped game. One switch: `GameConfig::editor` (false in the shipped build). Keys: `app/creation.{h,cpp}` `strip_creation` clears them every frame; commands refuse on `cfg.editor`. Each new creation-only thing: add it there + one line below. Test `jogo final: as teclas de criar...` (engine).
- Now: Tab (editor and its keys: Ctrl+Z/Y/D/A, M, B/End, G, Page Up/Down), F3 (numbers on screen), F5-F8 (test switches), F9 (start the match again; R is reload when the game aims, owner asked a key).
- Not yet gated (decide before shipping): conversation port 7788 (Claude's tests need it; the shipped game should open it only with `--port`), F12 photo (maybe a player feature), `--robot`, rewind history. Shipped build = a CMake option setting `cfg.editor = false`; not made yet (no release planned). Low.
