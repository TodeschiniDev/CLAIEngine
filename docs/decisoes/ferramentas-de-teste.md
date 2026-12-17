# Test tools (owner, 11/12/2026, `v0.9.42`)

Owner asked before fail-on-alarm: freeze enemies, visible sight cone, hearing radius, toggled any time.
- Game declares `test_switch { name, text, key = "F5".."F8", view }`. Engine F1-F4/F12 stay engine's.
- Toggle: key in game, checkbox in Ajustes panel "Testes" (editor), conversation `switch NAME`.
- `view = false` (match): goes through the input queue as player -1 `switch NAME`, applied at step start -> `state.switches`, read by `game.switch(NAME)`. Recorded, in fingerprint via state, replay repeats it.
- `view = true` (picture only): `World.views`, at once, also with editor open (paused).
- `gizmo { switch, shape = cone|circle, behavior, range, angle, facing, color }`: glowing dots on the ground per object of that behavior, sizes from its values (game writes them). `graphics/gizmos.cpp`.
- ProjetoFOB: FREEZE F5 (soldier stands, notices nothing, status "Congelado"), SHOW_SIGHT F6 (cone from `sight_range`/`sight_angle`, written each step), SHOW_NOISE F7 (player `noise` circle; 0 when silent = nothing drawn).
- Not yet: hearing of soldiers is the player's noise radius (soldier hears if inside it), so one circle on the player covers it. Line-of-sight occlusion not drawn (cone is range+angle only).
- A win with any match switch on never counts as proof a base is beatable (`plano-bases.md`).
- Cost to reverse: low.

## Time bar (`v0.9.46`, owner idea: tune crossings himself frame by frame)
- `simulation/rewind.h`: `Rewind` keeps 300 steps (snapshot after each + the recording's inputs, taken on first go back). App-owned; sim never reads it. Memory ~300 snapshots of state+physics (fine at slice size; watch on big maps).
- Commands (editor; by conversation `edit rewind <step>`, `edit redo`): `rewind` restores that step's snapshot, clears queue; `redo` truncates recording at the shown step and steps to the newest kept one with the same inputs, so changed tunables show their effect. Test: same inputs = same fingerprint.
- Tab out of the editor = `leave`: play continues from the shown frame; later past + recording dropped.
- Animation sync: puppets run on real time, so a restored state showed the wrong frame. Value `pose_time` (clip seconds since pose start, written by the game) makes the puppet `hold` that frame (fade-in weight t/0.25). Games without it unchanged.
- ProjetoFOB: crossing middle/release/glass/wall height are tunables (groups "Travessia: ..."). Measured: CLIMB_HEIGHT 3.45 -> 3.2 + redo raised hands exactly 0.25.
- Pose numbers (`v0.9.47`, owner changed the wrong animation by mistake): `tunable{pose=}`; panel shows them only under "Animação deste quadro" while the time bar is back on a frame where an object has that value `pose`; hidden everywhere else (also in the click-on-character window).
- Live (`v0.9.48`, owner: had to press R and redo): `tune` while back on a pose frame -> `redo_from` the step before the pose (`pose_span`), back on the frame shown; one per drawn frame; measured ~77 ms per redo (300 steps max). "Ver o lance" (`watch`): loops the pose span through kept snapshots (no stepping), slow = 1/4; numbers changed while looping replay at once. Code in `rewind.h` (`Watch`, `time_command`, `watch_frame`).
- Not done (in the proposal): hand/foot contact marks on screen; automatic hand/foot pull to contact (IK). Later if the owner wants.

- `v0.9.62`: conversation `step` did not fill the kept frames -> gaps -> `rewind` read out of range and the game fell (conversation only; played steps were always kept). Now `Game::stepped` keeps them and `remember` starts over on any gap. `edit point x y ctrl` = Ctrl+click.

## Test cycle and port (`v0.9.50`, 13/12/2026)
- Cause of my commands reaching the owner's game: SO_REUSEADDR on Windows lets two processes share a port. Removed there (kept on Linux). Taken port: owner's game opens without conversation (says so in the session log); `--port N` (mine) = error. Conversation `who` -> pid.
- `tools/game_test.py` (default game `../ProjetoFOB`): `up`, `ask "..."`, `down`, `status`, `pin <commit>`. Always use it; never launch or ask by hand.
- **Twin folder (owner, 16/12/2026: keep working while Claude tests; `v0.9.82`):** tests run in `../ProjetoFOB-teste`, own build: `up` mirrors src, tests, game/ from the owner's folder and the engine from this tree (only changed files); `assets`, `third_party`, `.downloads` are junctions (read only; never delete that folder recursively without removing the links first). Test edits are gone at the next `up`; nothing of the owner's is written. `pin` = the only step that needs his game closed: submodule, build and tests in his folder. First build 4 min, later ones fast. Old `.copias_teste` no longer grows.
- My session log goes to `ultimo_teste.txt`, owner's `ultima_sessao.txt` untouched.
- Rewind cost (300 steps, `tests --measure`): 135 pieces (ProjetoFOB today) 13 MB, 0.02 ms/step; 1000: 76 MB, 0.1 ms; 4000: 292 MB, 0.5 ms. Fine now; games without editor keep nothing. Over ~1500 pieces: keep only what changed between steps.
- `game_test.py maps` (17/12/2026): opens every map in the twin before a pin. v0.9.92 was tried on the lab map only and the game closed on opening the valley (a piece with an archetype not registered; game tests do not draw).
- **Owner records tests (`v0.9.97`, 17/12/2026, his idea: he does by hand in seconds what Claude does blind in minutes):** split = Claude: rules/numbers headless; owner: hands and eyes (aim, look, feel). Linha do tempo panel, "Gravar teste" (name + what should happen) = `record_test` (also `edit record_test <name> <says>`): `simulation/recorded_test.*`. Match since load/R replayed headless to collect facts = objects' values (game.set) and existence that differ from the start (start = step 0 merged with step 60: first-second setup is not news) and held still the last second. Refused if map/game changed mid-match or replay differs from his match. Ends at the frame shown (Linha do tempo back = cut there, his idea); starts at load/F9; editor player start kept as `start x y z`. Checkbox "problema": `game/recorded_problems/` (not run; listener lists new ones on his send; Claude: `edit follow <name>` in the twin restarts and plays his inputs, then look). File `game/recorded_tests/<name>.txt` (says, map, fact lines, recording). Game test `test_owner.cpp` replays every file on the game as it is now (level fingerprint not checked) and compares facts (numbers ±2%). Facts carry noise (patrolling soldiers): Claude trims fact lines when one arrives. Breaks on map/number changes: Claude reads what differs; owner re-records. Med.
- **Listener and notes:** `listen.py` wakes only on his "Enviar ao Claude"; then also prints `planning/notes.txt` if changed since last read (hash in temp). Not on notes alone (owner 17/12/2026: he may write and pause without wanting anything done). Missed his notes once before this.

