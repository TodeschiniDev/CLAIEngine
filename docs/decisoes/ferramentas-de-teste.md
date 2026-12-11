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

## Time bar (`v0.9.46`, owner idea: tune crossings himself frame by frame)
- `simulation/rewind.h`: `Rewind` keeps 300 steps (snapshot after each + the recording's inputs, taken on first go back). App-owned; sim never reads it. Memory ~300 snapshots of state+physics (fine at slice size; watch on big maps).
- Commands (editor; by conversation `edit rewind <step>`, `edit redo`): `rewind` restores that step's snapshot, clears queue; `redo` truncates recording at the shown step and steps to the newest kept one with the same inputs, so changed tunables show their effect. Test: same inputs = same fingerprint.
- Tab out of the editor = `leave`: play continues from the shown frame; later past + recording dropped.
- Animation sync: puppets run on real time, so a restored state showed the wrong frame. Value `pose_time` (clip seconds since pose start, written by the game) makes the puppet `hold` that frame (fade-in weight t/0.25). Games without it unchanged.
- Fatia1: crossing middle/release/glass/wall height are tunables (groups "Travessia: ..."). Measured: CLIMB_HEIGHT 3.45 -> 3.2 + redo raised hands exactly 0.25.
- Pose numbers (`v0.9.47`, owner changed the wrong animation by mistake): `tunable{pose=}`; panel shows them only under "Animação deste quadro" while the time bar is back on a frame where an object has that value `pose`; hidden everywhere else (also in the click-on-character window).
- Live (`v0.9.48`, owner: had to press R and redo): `tune` while back on a pose frame -> `redo_from` the step before the pose (`pose_span`), back on the frame shown; one per drawn frame; measured ~77 ms per redo (300 steps max). "Ver o lance" (`watch`): loops the pose span through kept snapshots (no stepping), slow = 1/4; numbers changed while looping replay at once. Code in `rewind.h` (`Watch`, `time_command`, `watch_frame`).
- Not done (in the proposal): hand/foot contact marks on screen; automatic hand/foot pull to contact (IK). Later if the owner wants.
