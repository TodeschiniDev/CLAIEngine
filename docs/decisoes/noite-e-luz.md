# Night and light (v0.9.66, 14/12/2026)

Gameplay first: dark hides, lamps/torches give away. Picture and match read the SAME lamps and hour.

## Engine
- `daylight{ hour, speed, bright }` (number or tunable name). `hour_now` = hour + elapsed × speed. `sky_at(hour)` (`simulation/daylight.cpp`): keyframe table (sky, ambient, sun, color, `day` = how well everything is seen with no lamp). Sun → moon where both are 0 (5.5 h, 19.5 h). Lamps on 18.8–6 h.
- `bright` = test switch (view only): noon picture, to build the map. The match still runs at its hour.
- `lamp{ archetype | behavior, x,y,z, color, range, intensity, angle, tilt, skip, bulb, night, off, on, turn }` (`lamps.h/.cpp`, `lua_lamps.cpp`). Offset from the base of the piece, turned with it. Every placed piece of the archetype shines. Measure bulbs: `asset_info <fbx> --ossos`.
- `game.light(o, stature)` 0..1 (head + chest; day 1, open under the moon 0.25, shade 0, lamps add; rays stop at walls). `game.hour()`. `game.lamp_hit(line, radius)`: bulbs near a bullet's line (models have no solid bulb).
- Deterministic: `detmath.h` only.
- Screen (`graphics/lighting.cpp`, `lighting.glsl` `lamp_light`): 12 lamps nearest to the camera target, fading before dropped. `light_at` repeats the shader's falloff: change both.
- Lamp shadows: 512 px squares under the sun's 2048 in the same texture (made only when lamps exist). One scene pass per lamp per frame.
- Shadow pipelines: `depth_bias_clamp` (else the slope bias erases a lamp's own post) and `enable_depth_clip` (else what is nearer than `skip`, e.g. the bulb's glass, is flattened and blocks everything).
- `meter` (conversation): F3 text + lamps on screen.
- Cost (RTX 4080 Super, yard, 12 lamps): 60 fps kept, +4 W. Weak GPUs NOT measured.

## ProjetoFOB (`game/night.lua`)
- Value `lit` each step + bar "Luz em você"; own shots light the player. Sight range × DARK_RANGE..1, noticing × DARK_NOTICE..1; bodies by their light.
- Torches at night (value `torch`, way `torch_way` turns smoothly). Shot at a bulb: `broken`, sound `bulb`. Aim picks the bulb on the line (else parallax misses it against the sky).
- CAMERA_TILT_DOWN 20 → 50 (could not aim at lamps from near).
- Knobs "Noite": HOUR 22, DAY_SPEED 0, DARK_RANGE 0.3, DARK_NOTICE 0.5, TORCHES 1. Tests run at HOUR 12; `test_night.cpp` at 23.

## Not done
- Soldiers do not react to a lamp going out, nor see the lit player's surroundings/shadow.
- Baked light for interiors: with the interiors stage (`predios.md`).
- Player torch, night vision, light switches.

## Soldiers and light (game, 15/12/2026; no engine change)
- Night: sight range part = DARK_RANGE + (LIT_RANGE 1.6 - DARK_RANGE) * lit; day keeps 1 (`night.range`, uses `game.hour`).
- `night.break_bulb` (bullet or stone): broken + sound "bulb" + `distract.call(lamp, bulb, hear NOISE_BULB 18 m, see OUT_SEEN 40 m at night, why 2)`. Seen = in SEE_ANGLE, `game.walls` 0 (a lamp's own post exactly between blocks it).
- `distract.lua`: shared by stone (why 1) and lamp (why 2); soldier status text by why.
- Stone aim: a bulb on the camera line becomes the target; path ends at a bulb; flying stone breaks bulbs it passes.
