# Enemy paths (navigation)

Decided 11/11/2026; in code 12/11/2026 (Faroleiros milestone 2).

- Recast & Detour 1.6 (zlib), industry standard. Med.
- Unlike animation/sound, paths change the match: must be deterministic.
- Navmesh built at level load from static objects only (axis-aligned boxes; static sphere → its box). Changed 12/11 from build-time file: one tool and file fewer, level changes need no extra step. Mesh fingerprint in `--impressao`, CI compares Win/Linux. If it ever diverges, back to the baked file (Low).
- Repeatability: Recast/Detour `qsort` (ties order differs per OS) replaced by a stable sort via force-included `engine/src/simulation/recast_config.h`, their code untouched. Recast `cosf` only decides max slope; axis-aligned faces are 0/90°, result independent.
- Use: `navigation { radius, height, step_height, size, cell }`; `game.heading(self, x, y, z)` = ground direction + meters left (nil = no path); conversation `path <name> x y z`; `game.nearby(self, radius)` lists close objects.
- Moving objects (pushed crates) not in the mesh: walkers avoid by physics. Live mesh (DetourTileCache) when needed.
- Queries run inside the sim step, one core, fixed order, our seeded random.
- Risk: Detour promises no cross-OS determinism; simple math (sqrt, rounding) with `-ffp-contract=off` should repeat; CI Win×Linux checks. Plan B: "recastnavigation-deterministic" fork, or own integer grid A* for small levels.
