# Character animation

Shared presentation rule in `apresentacao.md`: animation only reads the world; simulation never reads bones.

## Library: ozz-animation 0.17 (MIT) + ufbx 0.24 (PD/MIT). Med.
- ozz: mature, fast, blending, per-bone masks, IK. Dropped: own from scratch.
- Owner assets are **FBX** (Mixamo, Tripo): ufbx reads at load (meters, Y up, feet at y=0) and builds ozz skeleton + clips on the fly. No `gltf2ozz` or ozz files (back to them if loading gets slow: Low).
- Boundary (metrics): only `character_asset`, `retarget`, `fbx_import.h`, tool `asset_info` see ufbx; only they + `animator*` see ozz.
- Skin on the **GPU** (`skinned.vert/frag`, `skinned_gpu.cpp`): all bones in one buffer; scene light (`lighting.glsl`).

## Vocabulary (`archetype{}`)
- `visual` (skinned FBX, one or more meshes), `texture` (optional; untextured material uses its color in a generated 32 px swatch image), `scale`.
- `animations = { idle, walk, run, sprint, jump | jump_up, jump_loop, jump_land, armed_<state>, armed }`: file or `{ file, loop }`. `walk_speed`, `run_speed` (when the clip can't measure its own speed).
- `hold = { visual, texture, bone, support, support_at, support_turn, x, y, z, turn_x/y/z, scale }`: object in hand; with `support`, two-handed.

- `wear = { { piece, bone }, ... }`: other archetypes' models worn rigid on a bone (`personagem.md`).

## How
- `Puppets` (graphics) per character; animation time = sim steps + smoothing fraction (photos at the same step match). Model scaled to capsule height, turns to where it walks.
- Clip choice (`locomotion.cpp`, no files, testable anywhere): idle, or the gait whose measured clip pace is nearest body speed (less foot slide; 0.6×–1.6×); airborne only after 0.25 s and feet > 30 cm up (v0.9.22). Since v0.9.24 contact's added upward speed capped at 0.5 m/s per step (`bumps.cpp`; curb edge threw the body 52 cm; script jump and hill climbs unchanged). Jump in 3 parts or one clip stretched to landing; running leaves the landing. In-place clips: physics moves the body. 0.2 s blend.
- Armed (game value `armed`; 0 = gun stowed and hidden): full-body `armed_<state>` clips (p5: Pro Rifle Pack); without them `armed` upper body only (from `armed_from` bone up) over the legs.
- Clip `arms = "walk"` (v0.9.74): arms (from both shoulders) of another animation. Crouching with the gun stowed: no such clip in the packs; rifle crouch legs/torso + plain arms. "DuckUnderPass" clips tried: too hunched, face down.
- `v0.9.75` (owner: hands inside the waist; unarmed looked like slow motion). Cause of the slow motion: at 2.7 m/s the 4.15 m/s run clip played at 65%. Gait `jog` added (between walk and run); a clip that would play under 0.8 of its own speed counts double the gap. Unarmed now: `player/free/` (Universal Traversal, made for empty hands) idle, walk 1.35, run 4.0, sprint 6.8 m/s; jog = rifle walk legs + run torso.
- Borrowed arms: `arms_from = "Spine"` (torso too), `arms_phase` (other foot), `arms_still` (held at that phase, breathing). Cycle follows the legs' (`Animator::Pace`), glides on changes; root keeps its own clip's direction (`keep_upright`), else a rifle crouch's lean goes into the arms. Crouch idle = still at 0.1: forearm on the knee. Squat/ledge idle clips tried: curled up / sitting.
- Two-handed gun: from holding hand toward the other, top up. Support palm at `support_at` (m, in object) with clip's angle turned by `support_turn`. Hand turns, arm bends until the wrist is there (ozz two-bone IK, elbow on its side), hand turns again, half the new twist to the forearm. Fixed angle twisted wrist and deformed the arm (owner saw, 08/12/2026).
- Different skeletons (owner, like Unity Humanoid): bones matched by role (`humanoid.cpp`: "mixamorig:LeftForeArm" = "Left_LowerArm"); rest pose aligned to the clip's (A × T pose); hips scaled by height (`retarget.cpp`). Unreal names: see `travessia.md`.
- Body facing (v0.9.70): `facing` kept while moving when aiming or value `hold_facing` (sideways clips) — `cobertura.md`.

- `v0.9.80` (owner: rifle through the body; his WALL_SPEED is 3.5): `jog` only with empty hands and standing (its swinging arms held the rifle); keeping its facing, only clips for that side when there are any (`armed_run_left/right` added).

## Tests
- No assets (GitHub): photo of a 2-bone bar with checker texture; clip choice (`test_locomotion.cpp`).
- With owner assets in `inbox/` (his machine only): Tripo and Y Bot standing, 1.8 m, feet down, walk in place; arm reaches point; hand keeps clip angle; in level: idle → run → air, rifle at scale 1, stowed gun hidden, gun points forward.

## Deferred
- Foot IK (feet on slopes).
- Motion matching / learned (owner, 08/12/2026; Holden et al. 2020): needs hours of commercially licensed capture (LaFAN1 not for sold games, as far as known); we have short Mixamo clips. First: inertialization on clip changes.
