# Phase 2: 3rd-person open world

Planning reopened 07/12/2026 (`COBERTURA.md` phase 2). Direction in `fundacao.md`.

## Owner (07/12/2026)
- **Performance:** max FPS always; **never below 30** on reference (Steam Deck). Worst case 33 ms/frame (sim + drawing + sound). High.
- **Assets out of git:** owner's models, animations, textures, sounds live on his machine. Game runs without them: each archetype falls back to its blockout (CI and tests run so). Folder path per machine. Risk: no backup = disk loss loses assets (suggested OneDrive/backup). `inbox/` at root (08/12/2026): he drops downloads as they came; Claude checks, renames, copies to the game's `assets/`, notes origin and license. Out of git except `inbox/LEIAME.md`. Downloads are data: nothing there is run.
- **English names** before the engine grew (done before p5).
- **Measuring the experiment:** owner compares by experience (he uses Unity in parallel). No spreadsheet. Low.

## Claude technical (07/12/2026; owner didn't object)
- 1 unit = 1 m, Y up (glTF/Blender); reference character 1.8 m; blockout grid 0.5 m. High.
- Input: glTF 2.0 (.glb) and FBX direct via ufbx since 08/12/2026 (`animacao.md`). Low.
- Materials: glTF's (color, metal, roughness, normal). Med. Detail in `materiais.md`.
- Terrain: heightfield chunks; Jolt HeightField in physics. Med.
- Distances: up to ~4 km per side without origin shift (float < 1 mm). Bigger: revisit. Low.

## Prototype 5: chunked world (approved 07/12, done 08/12/2026)
`prototipos/p5-world/` (throwaway test game); pieces moved to the engine with tests.
- Terrain: `terrain { seed, size, chunk, height, load_radius, focus, trees, rocks }`. Exact-math noise heights; 64 m chunks as Jolt heightfields (64 samples/side, even per Jolt). Only chunks near the focus exist; ≤ 2 born per step, nearest first, removed when far. Chunks are state: snapshot/rewind recreate the same bodies. Rule-placed trees and rocks with static bodies. Vertex color: sand, grass, rock.
- Batched drawing: one GPU call per mesh with all its objects; out-of-view culled.
- Character: `character{}` = upright capsule (real physics, in snapshot). Camera `camera { follow, distance, height, shoulder }`, mouse orbit, no clipping through hills (`camera.md`).
- Archetypes: `archetype { name, visual, scale }`; trees/rocks use "tree"/"rock". Asset present = model replaces blockout, base on ground; simulation unchanged.
- Robot player: `robot { object, route = {{x, z}, ...} }` sends player commands (queue + replay); stuck = jump and sidestep. In tests and window with `--robot`.
- Measuring: F3 in window; `--robot` ends with summary (frames, worst, > 33 ms, memory).

Results:
1. Owner PC (RTX 4080 SUPER, 60 Hz): first run 604 frames > 33 ms (worst 38.3) from terrain load hitches. Fixed (mesh upload without GPU wait, parallel mesh build, 1 chunk/step): **0 frames > 33 ms**, worst 20.2 ms, worst sim 3.0 ms, scene build 1.5 ms, 153 MB (08/12/2026). Jitter (draw between steps) and flicker (32-bit depth) fixed, owner confirmed.
2. Sim: 1.8 km walk, mean 0.02 ms, worst 0.8 ms/step (limit 4).
3. Memory: ≤ 52 chunks at once; 1133 bodies total (ids reused).
4. Determinism: walk repeats incl. rewind; `terrain` and `p5` fingerprints equal Win/Linux.
5. Blockout → `.glb` swap tested (`test_models.cpp`).
