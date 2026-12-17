# Walls and fences (owner 16/12/2026, `v0.9.86`)

- Tool 7, like the road tool: click points, the wall stands between them over the ground; kind, height, gap for a gate. Simple blocks first, models later.
- `fence { name, kind, height, closed, points, gaps }` in placed.lua is what is kept; the blocks (`World::fence_pieces`, objects `<fence>_<n>`) are derived (`simulation/fence.cpp`), made again when the fence, the ground or a road changes, only those that differ. Not in `doc.placed`: the select tool and the paint do not take them. Med.
- Kinds: `wall` (2.85 m, climbed like `block_wall`), `wood` (1.2 m, post and boards: seen and shot through, jumped over running), `wire` (2 m). Archetypes `fence_<kind>` give the color if the level has them.
- Follows the ground in steps: looked at every 2 m, level parts joined up to 10 m (fewer bodies). Foot 0.3 m down.
- Gap = stretch + part of it + width; stays where it was when points are added or taken out (`keep_gaps`).
- Numbers rounded to mm and 0.01 degree: same blocks on Windows and Linux.
- Gap button stays armed until Esc (owner, `v0.9.87`).
- **Gates (`v0.9.88`, owner 16/12/2026: opened by a button inside the guard post; he puts one near each gate).** `gates = "0 2"` in fence{} = which gaps have a leaf; new gaps get one (checkbox "Portão que abre"), gaps made before stay open until ticked. Props: REQ-05.
  - Leaf = object `<fence>_gate<gap>` (`fence_gate`), slides beside the wall on the inner side, toward the longer free wall. Openness = where `origin` is, so snapshots and rewind need nothing more. `game.slide(gate[, open])`; behavior "gate" if the game defines it.
  - Paths: each gate is its own area in the navmesh; shut = those polygons off (`Navigation::shut`, `sync_gates` each step). No rebuild (0.5 s). Max 62 gates. Low.
  - ProjetoFOB `gate.lua`: F at `block_button` (nearest gate within `GATE_REACH` 30 m), `GATE_TIME` 3 s, soldiers hear at `NOISE_GATE` 20 m, waits for who stands in the way.
  - `building { name, pieces }` in the level = ready-made building in the Peças panel ("Prédios"), placed whole (`place building/<name>`). First: Guarita (kit model + button panel). Later the six buildings.
  - **Wide gate (`v0.9.91`, owner: several gaps, one bigger gate):** a gap put (or widened) within 1 m of another of its stretch joins it: one gap, one leaf, the older one's name (`join_gaps`, `edits_fences.cpp`; up to 30 m). Not across a corner. Low.
  - Open: soldiers do not press the button (a route through a shut gate stops at it); hinged gates for people.
- **Models (`v0.9.89`):** `fence_look { kind, piece, post, rail, height, length }` in the level; `fence_skins` = what to draw (picture only), blocks stay as collision and are hidden. One piece per ~2 m, stretched, outside (+z) turned outward by the points' winding; posts at corners, ends, gaps; gates have their own. Wide gates: several leaves side by side. No file = blocks.
- Open: climbing uses one animation, made for ~3 m; a vault over the low fence.
- CI lesson: two `inline num()` (engine, tests) with one name = the linker picks either (failed only on Linux). Test helpers: `static`.
