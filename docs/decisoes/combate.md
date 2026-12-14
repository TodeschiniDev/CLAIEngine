# Combat (slice step D)

Soldiers shooting, health, cover, flanking: `combate-soldados.md`.

Stages (owner approved 13/12/2026; he tests each): 1 player shoots (done, `v0.9.56`); 2 soldiers shoot, player health, death, restart (done, `v0.9.58`); then simple mission (keycard, leave); 3 soldiers take cover, flank (done, `v0.9.60`); 4 feel: sounds, flash, marks, recoil (done, `v0.9.64`).

## Stage 1
- Keys: right button held = aim, left = shoot (not aiming: takedown), R = reload. Restart left R for the pause menu. Pad: LT, RT, X reload, d-pad right = action (was X).
- Engine `controls{ aim = true }`: while aiming, one more input per step, `aim <eye> <direction> <trigger>`. Why: the sim never reads the camera, replays must repeat the shot. Lua: `game.aim(n)`; `game.command(n)` skips it. `PlayerKeys` keeps presses made in a frame without a step.
- Bullet = instant ray (no travel). Eye ray finds the aimed point (starts beside the player), then a ray from the right shoulder to it: cover in front of the gun stops it. Spread random from the sim's generator.
- Head = top 0.30 m of the capsule and < 0.17 m from its axis; beside the head it flies on. Body 34 of 100, head 100. No per-limb shapes: enough for now.
- Hit soldier: alert at once, calls others. Noise 60 m. Fallen: not solid, held in place, others still find it.
- Body: values `upper` (pose over the legs), `aim_pitch` (faces `facing` while walking, legs use walk_left...), `one_hand` (reload: gun stays in the right hand). `raise_gun` turns three back joints: gun within 0.1 deg of the target, measured.
- Camera: values `aiming` (closer, slower turn) and `camera_lower` (crouched 0.45 m: what it sees, it hits).
- Picture: `crosshair{}` (opens with the spread, orange = hit, red = fell), `panel{ text = true }`, `game.trace`.
- Tools: `hold aim|fire on|off`; `limbs` says where the held item points; `look` does not move the player's aim.

## Stage 4 (14/12/2026)
- No sound files: `sound{ parts = {...} }` layers noise and sliding notes (`slide`, `at`). `game.sound(name, object | x, y, z)`: side, distance (`reach` = half as loud), duller and later when far (`audio/hear.cpp`). Walls do not muffle yet.
- Soldiers' shots, alerts and steps come from where they are; impact; whiz when a bullet passes < 2 m from the head. Steps heard by the owner ≠ what soldiers hear (value `noise`).
- `game.trace(..., holder, light)`: flash lights around it (shares the 8 point lights). `game.mark`: hole + sparks on still things, last 150, goes with the piece (glass broken).
- Recoil: values `shots` (counter), `kick`, `kick_side` (deg) -> `CameraRig::kick`: jumps, comes back after 0.12 s minus what the player pulled. Enters the sim only through the aim command: replay-safe. Knob RECOIL 0.55 (9 shots = 3.4 deg, back to 0). Value `recoil`: drawn gun jumps; a hit body x3.
- Picture must not use `game.random` (it changed who got hit); vary with `game.step()`.

## use("file")
`game/combat.lua` apart from behaviors.lua. Returned table locked, only functions and constants, checked as behaviors are; text in the level fingerprint (replay of another version refused), file watched for reload.

## Known
- Shot drawn from the gun's tip as posed (`trace` last argument = holder; tip = last cm of the item's mesh along z, found on load, any weapon); streaks cast no shadow (`v0.9.57`; owner saw it leave from above the rifle). The bullet itself still starts at the shoulder.
- Magazine count only as text; no shell ejected, magazine not drawn apart.
- Shot in the air they stay where hit.
- Replay recorded in a game opened with a chosen "Posição inicial" (`player_start.txt`) diverges at once: the start point is not in the recording. Found 13/12/2026, older than combat; open.
