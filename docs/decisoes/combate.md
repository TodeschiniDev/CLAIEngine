# Combat (slice step D)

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

## Stage 2 (13/12/2026)
- `game/fight.lua` (Fatia1). Alert + sees the player within 25 m: stands, aims, 0.9 s, bursts of 3, pause ~1.1 s, comes up to KEEP_AWAY between bursts. Losing sight resets the reaction time. Holds fire with a comrade or a wall between; its bullets do not hurt comrades. No ammo count for soldiers.
- Same `fire()`/`bullet()` as the player. Spread 2.5 deg, x1.5 first burst, x1.6 player running. Crouched: nothing over CROUCH_STATURE x 1.8 m is hit (capsule stays tall), so low cover protects.
- Player 100 health, 10 a hit, back 15/s after 5 s without hits. Dead: falls (after a crossing, if in one), soldiers stand guard, 3 s, `game.finish("you_died")`, menu restarts.
- Engine `hurt{}`: red edges + arc on the side of the shooter (`build_overlay` takes the View).
- Time to die, `tests.exe --fight` (rerun after tuning): 3 soldiers standing 8 m 2.5 s, 15 m 3.8 s, 24 m 7 s; 1 soldier 5.5 / 7 / 11.5 s; running or crouched about x1.5.
- Switch NO_DEATH ("Você não perde vida").

## Stage 3 (14/12/2026)
- `game/tactics.lua` + `game/legs.lua` (walk, stand) in Fatia1. No cover points in the editor: 31 rays fan out from the player toward the soldier, the far side of what they hit is the candidate. Works in any map or player base.
- Low piece (clear at 1.4 m): kneels, stands to shoot. Tall: needs a corner within 1.3 m, steps out. Cycle: hide ~1.5 s, out, 0.9 s aiming, 2 bursts, hide. Player goes around it: leaves it. Shot while out: hides. Shot while hidden: other place.
- Whoever sees the player tells alert soldiers within CALL. 6 s with nobody seeing: they come to look.
- Flank: a third of the alert team (FLANK_PART) goes 80 deg around at 13 m, others hold. Side = shorter way, 15 m penalty if a comrade took it. Same soldier again after 25 s. Then fights from there 8 s before looking for cover.
- Kneeling soldier is hit up to 1.15 m (as drawn; head bone measured 0.99). Behind a 0.7 m barrier the head shows: on purpose, the player's chance.
- Time to die standing still, soldiers with cover (`tests.exe --fight`): 3 at 8/15/24 m 4.3 / 10 / 13.5 s; 1: 8 / 19 / 35+ s.
- Path map had the 1 m doors closed (card room's soldier never got out): radius 0.3, cell 0.15. Costs ~0.5 s to make, so the engine remakes it once, on closing the editor (match stands still in it), not per piece.
- Open: no covering fire at the last place seen; all in cover may shoot at once.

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
