# Test tools (owner, 11/12/2026, `v0.9.42`)

Owner asked before fail-on-alarm: freeze enemies, visible sight cone, hearing radius, toggled any time.
- Game declares `test_switch { name, text, key = "F5".."F8", view }`. Engine F1-F4/F12 stay engine's.
- Toggle: key in game, checkbox in Ajustes panel "Testes" (editor), conversation `switch NAME`.
- `view = false` (match): goes through the input queue as player -1 `switch NAME`, applied at step start -> `state.switches`, read by `game.switch(NAME)`. Recorded, in fingerprint via state, replay repeats it.
- `view = true` (picture only): `World.views`, at once, also with editor open (paused).
- `gizmo { switch, shape = cone|circle, behavior, range, angle, facing, color }`: glowing dots on the ground per object of that behavior, sizes from its values (game writes them). `graphics/gizmos.cpp`.
- Fatia1: FREEZE F5 (soldier stands, notices nothing, status "Congelado"), SHOW_SIGHT F6 (cone from `sight_range`/`sight_angle`, written each step), SHOW_NOISE F7 (player `noise` circle; 0 when silent = nothing drawn).
- Not yet: hearing of soldiers is the player's noise radius (soldier hears if inside it), so one circle on the player covers it. Line-of-sight occlusion not drawn (cone is range+angle only).
- A win with any match switch on never counts as proof a base is beatable (`plano-bases.md`).
- Cost to reverse: low.
