# Walls and fences (owner 16/12/2026, `v0.9.86`)

- Tool 7, like the road tool: click points, the wall stands between them over the ground; kind, height, gap for a gate. Simple blocks first, models later.
- `fence { name, kind, height, closed, points, gaps }` in placed.lua is what is kept; the blocks (`World::fence_pieces`, objects `<fence>_<n>`) are derived (`simulation/fence.cpp`), made again when the fence, the ground or a road changes, only those that differ. Not in `doc.placed`: the select tool and the paint do not take them. Med.
- Kinds: `wall` (2.85 m, climbed like `block_wall`), `wood` (1.2 m, post and boards: seen and shot through, jumped over running), `wire` (2 m). Archetypes `fence_<kind>` give the color if the level has them.
- Follows the ground in steps: looked at every 2 m, level parts joined up to 10 m (fewer bodies). Foot 0.3 m down.
- Gap = stretch + part of it + width; stays where it was when points are added or taken out (`keep_gaps`).
- Numbers rounded to mm and 0.01 degree: same blocks on Windows and Linux.
- Open: the gate itself (a door that opens); climbing uses one animation, made for ~3 m; a vault over the low fence.
- CI lesson: two `inline num()` (engine, tests) with one name = the linker picks either (failed only on Linux). Test helpers: `static`.
