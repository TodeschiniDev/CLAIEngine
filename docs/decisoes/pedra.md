# Throw stone (distract) — v0.9.68, aimed arc v0.9.69

- v0.9.69: G / LB HELD -> held command `toss ex ey ez dx dy dz lift` each step (like `aim`; `game.toss(player)`; `game.command` skips it). Let go -> one-step `throw`. Right button / LT / B while held = cancel (no aim). Wheel (pad d-pad up/down) while held: lift ±0.1 (0..1, kept per player in `PlayerKeys`), wheel does not zoom then. Test `test_toss.cpp`.
- Game computes the path every held step (`stone.plan`): lift = launch angle THROW_LOW 10° .. THROW_HIGH 70° (raised if target too high), speed solved; path followed by 0.05 s ray segments, first hit ends it. Values arc_x/y/z, arc_vx/vy/vz, arc_t -> `gizmo{ shape="arc" }` (always on) draws ribbon + ring. `throw` launches exactly that. Hand: +0.55 m standing, +0.05 crouched.
- Landing precision measured live: <= 0.15 m (needs zero Jolt linear damping on small loose bodies; landing kills 85% horizontal speed).
- Key G also = editor grid (editor only; Ctrl+G not sent).
- Game (`ProjetoFOB/game/stone.lua`): target = camera ray hit within THROW_RANGE (25 m); sky -> ground under the far point. Start: right hand. Flight time = horizontal dist / THROW_SPEED (13 m/s), clamp 0.25–2 s; vy solved for gravity.
- Stone = `game.create("sphere", r 0.06, behavior "stone")`; velocity set on its first step via impulse (create has no velocity field).
- Landing = first velocity jump > 2 m/s vs free fall -> sound "stone" + soldiers within NOISE_STONE (14 m), halved per wall (`game.walls`), get `distract_x/z`. After landing: friction impulse. Removed after 30 s.
- Soldier: distract -> suspicious (state 1), goes to the spot; repeats if already suspicious; ignored in alert. Status "ouviu um barulho".
- Engine: small (r < 0.15) loose non-capsule bodies use Jolt LinearCast (fast stone went through the heightfield). Test `test_create`.
- Knobs: STONES (0 = infinite, owner default), THROW_RANGE, THROW_SPEED, THROW_WAIT, NOISE_STONE.
- Sound: made-up parts; owner may drop files in `assets/sounds/stone/` (no stone impact in the bought packs).
- Not done: throw animation (none exists), stone count on the HUD.
- Lamp aim assist (15/12/2026, owner: hard to hit): bulb within LAMP_AIM 4° of the look line and in plain view (ray stops 0.35 m short: own shade ignored) becomes the target; locked path drawn orange (value arc_lamp = time, arc_t nil; second arc gizmo).
