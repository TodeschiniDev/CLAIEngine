# Stealth player (ProjetoFOB step B, 10/12/2026, v0.9.34–36)

## Engine × game
- **Engine:** new keys become commands; clip choice knows stance and pose; sight accepts a lower target. No game rules.
  - Keyboard (owner, v0.9.35): keys walk, left Shift held runs. `controls { walk = 0.45 }` = `move` size without Shift (no `controls{}` = 1). C = `crouch`; left click = `attack`. Pad: light stick walks; B = `crouch`, RB = `attack`. Later keys: G throw (`pedra.md`), Q/Y cover (`cobertura.md`).
  - Value `stance` (text): `<stance>_<state>` clips first (`crouch_idle`, `armed_crouch_walk`); missing clip = normal.
  - Value `pose` (text): plays that clip once and holds the end (downed soldier). Pose clips in `poses = { down = "..." }` in `archetype{}` (any name; `animations` keeps a closed list against typos).
  - `indicator { fill = "<value>" }`: a ball grows with the value (0–1; 0 hidden) inside a dotted full-size globe (owner, v0.9.36); no value = full.
  - `game.sight(..., stature)`: 1 = whole target; 0.5 = half height (crouched: 0.88 m wall hides).
- **Game (ProjetoFOB):**
  - Noise by gait, not speed: walking heard at 2 m; running 8 m; crouched none.
  - Crouched in the open (v0.9.36): seen at 60% range, noticed at half speed.
  - All numbers are knobs (`ajustes-no-editor.md`).
  - Noticing takes time (owner, v0.9.35): 0→1 in 1.5 s + 0.12 s/m seeing the whole player (7 m: 2.3 s); yellow at half (goes to look), red at the end. Ball white while noticing, yellow toward red; low sound at yellow, high at red.
  - C toggles `stance = "crouch"` and `stature = 0.5`; jump stands up.
  - Takedown (click): soldier ≤ 1.6 m, not alert, player behind (> ~105° from his facing). Stays down (`down`, pose `down`), never wakes.
  - Soldier seeing an unfound downed one: he and those within 30 m search around (orange). Bump distance 0.9 m (was 1.5) to allow approach from behind.
- Reverse: Low.

## Walking alone (`v0.9.87`, owner 16/12/2026)
- Cause 1: "move 0 0" is sent once on release; a frame without a step (or menu, editor) lost it and the body slid by friction. `PlayerKeys::due/taken` keeps it until a step takes it.
- Cause 2: standing on a slope slid down. `legs.hold`: keeps to the spot where it stopped (`still_x`, `still_z`), but a too steep bank still carries down.

## Not yet
- Downed body still an upright capsule in physics (blocks passage, hides like a person). Changing needs engine create/destroy: when it bothers.
- No unarmed crouch animation (stands visually).
