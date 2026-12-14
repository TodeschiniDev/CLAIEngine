# Combat (slice step D)

Stages (owner approved 13/12/2026; he tests each): 1 player shoots (done, `v0.9.56`); 2 soldiers shoot, player health, death, restart; then simple mission (keycard, leave); 3 soldiers take cover, flank; 4 feel (sounds, flash, marks, recoil).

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

## use("file")
`game/combat.lua` apart from behaviors.lua. Returned table locked, only functions and constants, checked as behaviors are; text in the level fingerprint (replay of another version refused), file watched for reload.

## Known
- Shot drawn from the gun's tip as posed (`trace` last argument = holder; tip = last cm of the item's mesh along z, found on load, any weapon); streaks cast no shadow (`v0.9.57`; owner saw it leave from above the rifle). The bullet itself still starts at the shoulder.
- Magazine count on screen only as text; no shell, no recoil, plain sounds: stage 4.
- Soldiers do not shoot back yet. Shot in the air they stay where hit.
- Replay recorded in a game opened with the owner's "Jogador aqui" (`player_start.txt`) diverges at once: the start point is not in the recording. Found 13/12/2026, older than combat; open.
