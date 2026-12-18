# Architecture coverage

States: DECIDED, DEFERRED (why), DROPPED, OPEN. Planning ends with no OPEN. Detail in `DECISOES.md`.

| Area | State | Summary |
|---|---|---|
| Phase 1, 23 areas | DECIDED | `fundacao.md` and the topics of `DECISOES.md`; prototypes 1-4 |
| Multiplayer | DEFERRED | owner 09/12/2026: online later; determinism kept |
| Base resources | DECIDED | produced by the base's own buildings + studies stolen from others (`visao-bases.md`); numbers at plan step 4 |
| Being invaded | OPEN | loss with cap decided; who attacks offline, how production counts time open (`visao-bases.md`) |
| Online: bases, seasons, factions, cosmetics | DEFERRED | Steam first, server when trust demands; after invading is fun (`visao-bases.md`) |
| Base buildings | DECIDED | six for the first base (`predios-da-base.md`) |
| Real Steam Deck test | DEFERRED | owner may borrow one; Linux CI closest until then |
| Backup | DONE | GitHub (code, maps) + `tools/backup.py` to OneDrive (art, originals) |
| Packing art for release | DEFERRED | when a game ships |
| Engine license | DEFERRED | only if shared |
| Mods | DEFERRED | `tuning.lua` is a first step; decide on release |
| Consoles | DROPPED | cheap care kept |

## Phase 2: stealth, player bases (since 07/12/2026)
Direction: `visao-bases.md`; order: `plano-bases.md`.

| Area | State | Summary |
|---|---|---|
| Steep ground | DONE (v0.9.84) | one limit for player and soldiers, crossed arrows (`terreno.md`) |
| Units, archetypes (blockout → final asset) | DECIDED | 1 unit = 1 m; `archetype{}`, `kit{}` |
| Text-command tools + visual editor | DECIDED | `editor.md`; brush, roads, panels, whole buildings, levels, paint, walls, power lines done |
| Tree planting tool | OPEN | owner asked 16/12/2026, later; brush that spreads model trees naturally (`editor.md`) |
| Asset pipeline | DECIDED | FBX/.glb outside git; missing → blockout; sources in `docs/assets.md` |
| Target machine, perf budget | DECIDED | Steam Deck, ≥ 30 fps (33 ms); perf tests in p5 |
| Gameplay bots | DECIDED | `robot{}` script + queued commands |
| Chunked world, terrain, far coordinates | DECIDED | game no longer open world (lots, 15/12/2026); kept in the engine. p5: chunks, deterministic Win × Linux; ~4 km without origin shift |
| 3rd-person rendering at scale | OPEN | batching, culling, textures, shadows, `_N`, `_R`, sky light (`materiais.md`); urban area not measured |
| Buildings, interiors light | OPEN | plan in `predios.md` (slice steps 3-5); first gap of `alvo-visual.md`; limit of 12 lamps shows in the new Command |
| Night, lamps, day cycle | DONE (v0.9.66) | `noite-e-luz.md`; weak GPUs not measured; lamp out draws soldiers, lit seen farther (game) |
| Character: control, shoulder cam, animation | DECIDED | p5 (`animacao.md`); aim/shoot with combat; foot IK missing |
| Traversal | DECIDED | barrier, window, glass, wall (`travessia.md`); ladder, door the same way |
| Motion matching | DEFERRED | needs hours of licensed capture |
| Vehicles | OPEN | Jolt has deterministic car |
| Combat, shooting | DECIDED | 4 stages done, keycard mission done (`combate.md`, `missao.md`); other weapons, grenades when asked |
| Enemies: perception, behavior | DONE | `soldados.md`, `combate-soldados.md`; tiled world nav deferred |
| Player save (base, stock, studies) | OPEN | versioning decided; contents at plan step 4 |
| Player ground work on a lot (roads, uneven ground) | OPEN | terrain is shared and never edited (11/12/2026); owner 18/12/2026 wants player roads. Options: roads that follow the ground, no cut (lean); lot-local terrain diff in base.base; lots shipped with plateaus/roads. Foundations under buildings on slopes. Decide at plan step 5 |
| UI: HUD, map, menus | OPEN | Clay when menus grow |
| Recorded sounds, walls muffling | DONE (v0.9.67) | `som.md` |
| Distraction: thrown stone | DONE (v0.9.69) | `pedra.md`; aimed arc + height; throw animation not done |
| HUD pictures, visibility eye | DONE (v0.9.71) | `indicador.md`; placeholder art |
| Player cover (wall, low barrier) | DONE (v0.9.70) | `cobertura.md`; no back-to-wall pose yet |
| See-through drawing in the world | DONE (v0.9.69) | `veu.md`; glass DEFERRED by owner (15/12): needs Glass material from modeler + sorting |
| Music, room echo | OPEN | packs have little music; decide with the owner |
| Measuring the experiment (AI engine × Unity) | DECIDED | owner compares by experience |

## Planning state
Phase 1 done 11/11/2026. Phase 2 ends with no OPEN. Paper decisions get proven in code.
