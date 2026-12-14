# Architecture coverage

States: DECIDED, DEFERRED (why), DROPPED, OPEN. Planning ends with no OPEN. Detail in `DECISOES.md`.

| Area | State | Summary |
|---|---|---|
| Phase 1, 23 areas | DECIDED | languages, platforms, determinism, scene, C++/Lua, video/window/sound/pad, physics, saves+migration, engine version per game, reference machine, game conversation, log+replay, identical test photos, glTF+reload, Win+Linux CI, metrics, UI/fonts/translation, animation, navigation, 3D sound, viewer, licenses. Prototypes 1-4 |
| Multiplayer | DEFERRED | owner 09/12/2026: online later; determinism kept |
| Resources and invasions | OPEN | owner: how resources are earned; what the invaded base owner gains/loses (`visao-bases.md`) |
| Real Steam Deck test | DEFERRED | owner may borrow one; Linux CI closest until then |
| Packing art for release | DEFERRED | when a game ships |
| Engine license | DEFERRED | only if shared |
| Mods | DEFERRED | `tuning.lua` is a first step; decide on release |
| Consoles | DROPPED | cheap care kept |

## Phase 2: stealth in an open world, player bases (since 07/12/2026)
Owner direction: stealth, player bases (`visao-bases.md`); single player; owner assets. Priority: playable slice (`fatia-1.md`).

| Area | State | Summary |
|---|---|---|
| English names in code | DECIDED | done `v0.6`; comments as files are touched |
| Units, archetypes (blockout → final asset) | DECIDED | 1 unit = 1 m; `archetype{}`, `kit{}` |
| Text-command tools + visual editor | DECIDED | `editor.md`; brush, roads, panels done; buildings to do |
| Asset pipeline | DECIDED | FBX/.glb outside git; missing → blockout; sources in `docs/assets.md` |
| Target machine, perf budget | DECIDED | Steam Deck, ≥ 30 fps (33 ms); perf tests in p5 |
| Gameplay bots | DECIDED | `robot{}` script + queued commands |
| Chunked world, terrain, far coordinates | DECIDED | p5: chunks, deterministic Win × Linux; ~4 km without origin shift |
| 3rd-person rendering at scale | OPEN | batching, culling, textures, shadows, `_N`, `_R`, sky light (`materiais.md`); urban area not measured |
| Buildings, interiors, day cycle light | OPEN | plan in `predios.md` (slice steps 3-5) |
| Character: control, shoulder cam, animation | DECIDED | p5 (`animacao.md`); aim/shoot with combat; foot IK missing |
| Traversal | DECIDED | barrier, window, glass break (`travessia.md`); more clips (wall, ladder, door) reuse the same way |
| Motion matching | DEFERRED | needs hours of licensed capture |
| Vehicles | OPEN | Jolt has deterministic car |
| Combat, shooting | OPEN | stages 1-2 done: both sides shoot, player health, death (`combate.md`); cover and flanking done, feel next; keycard mission done (`missao.md`) |
| Enemies: perception, behavior, big-world paths | OPEN | A1, A2 done (`soldados.md`); tiled world nav deferred |
| Open-world save | OPEN | versioning decided; what to save missing |
| UI: HUD, map, menus | OPEN | Clay when menus grow |
| Music, recorded sounds, walls muffling | OPEN | placed sounds done (`combate.md`, stage 4) |
| Measuring the experiment (AI engine × Unity) | DECIDED | owner compares by experience |

## Planning state
Phase 1 done 11/11/2026. Phase 2 ends with no OPEN. Paper decisions get proven in code.
