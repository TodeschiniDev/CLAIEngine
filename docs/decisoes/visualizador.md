# Level viewer

Proven in prototype 4 (11/11/2026, `prototipos/p4-visualizador/`): p2 simulation + p3 graphics.

- Owner sees the level in real physics: ground, boxes, spheres with rotation and color. Graphics only read the world (`scene.cpp`). Low.
- Owner plays: keys become inputs in the same queue (recordable, replayable). P pause, R restart, F12 photo. Camera controls today: `camera.md` (Q/E turn removed in game, v0.9.70). Low.
- Editing `level.lua`/`behaviors.lua` with the window open restarts the level; level error keeps the old one and warns. Low.
- Conversation works with the window open (port 7777; Claude's test game 7788), plus `photo <name>`: Claude sees what the owner sees. Low.
- Proof: step-300 photo (physics + Lua + drawing) pixel-identical on owner PC, CI Windows and Linux.
- Known limits: held key = one input per step (replay grows; engine should record changes only); reload restarts from scratch.
- Two players one screen: P1 keyboard, P2 pad (or arrows + Enter without pad), each with its number in the queue.
- Lights: `environment{}` (sky, fog, ambient), `light{}` (on object or fixed), `beacon{}` (rotating beam). Presentation only.

## Tuning and menus (12/11/2026, Faroleiros milestone 4)
- `tuning.lua` (owner, to test without asking Claude): optional `tuning { NAME = value }`, one per line with a comment. Behaviors read `game.tuning("NAME")` (wrong name = teaching error). Loaded first; window watches and restarts on save, keeping the start menu choice. In the level fingerprint. In-game sliders: later done as `knob{}` (`ajustes-no-editor.md`).
- Menus (`menu.cpp`, no SDL, testable): `start_menu { title, options = {{ text, command }} }` (choice = player 0 command at step 0); pause with P/Esc/Start (Continue, Restart, Quit); end when the game calls `game.finish(key)`. Arrows/W/S/d-pad/stick; Enter/Space/A confirm. Esc no longer closes the window.
- Conversation: `overlay` describes the open menu; `menu <n>` picks option n.
- Texts by key and language (`strings{}`), engine menus in pt and en; missing → pt → the key.
- `change_environment{}` blends sky, fog, light between two moments (dawn).
