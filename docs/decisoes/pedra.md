# Throw stone (distract) — v0.9.68

- Key G (pad LB) -> command `throw ex ey ez dx dy dz` (camera eye + look dir; `scene.cpp player_command`). G also = editor grid (editor only; Ctrl+G not sent).
- Game (`Fatia1/game/stone.lua`): target = camera ray hit within THROW_RANGE (25 m); sky -> ground under the far point. Start: right hand. Flight time = horizontal dist / THROW_SPEED (13 m/s), clamp 0.25–2 s; vy solved for gravity.
- Stone = `game.create("sphere", r 0.06, behavior "stone")`; velocity set on its first step via impulse (create has no velocity field).
- Landing = first velocity jump > 2 m/s vs free fall -> sound "stone" + soldiers within NOISE_STONE (14 m), halved per wall (`game.walls`), get `distract_x/z`. After landing: friction impulse. Removed after 30 s.
- Soldier: distract -> suspicious (state 1), goes to the spot; repeats if already suspicious; ignored in alert. Status "ouviu um barulho".
- Engine: small (r < 0.15) loose non-capsule bodies use Jolt LinearCast (fast stone went through the heightfield). Test `test_create`.
- Knobs: STONES (0 = infinite, owner default), THROW_RANGE, THROW_SPEED, THROW_WAIT, NOISE_STONE.
- Sound: made-up parts; owner may drop files in `assets/sounds/stone/` (no stone impact in the bought packs).
- Not done: throw animation (none exists), arc preview, stone count on the HUD.
