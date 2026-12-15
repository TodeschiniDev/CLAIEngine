# Determinism and physics

Proven in prototypes 1–2 (11/11/2026). Each push: Windows (MSVC) and Linux (gcc) must give the same fingerprint.

- Proof: 1200 steps of a 45-box stack with 12 falling balls and a random-jumping ball; 90k math results; replay recorded on Windows replayed on Linux. Identical.
- gcc/clang `-ffp-contract=off` (no fused math); MSVC doesn't fuse by default. Low.
- Own double math (sin, cos, tan, arcs, exp, log, pow) from +, ×, ÷, sqrt only (IEEE-exact). Error < 1e-13 vs system. Med.
- Lua `math.*` and `^` use it (`^` via `luai_numpow` → `clai_pow` in `lua_config.h`). Prototype 1 still used system math (frozen).
- Jolt 5.6.0 cross-platform deterministic mode (disables FMA itself). One entry (`physics.cpp`); nothing else sees Jolt (metrics rule). Single-core physics for now. Med.
- World snapshot = game state + Jolt `SaveState`. Restore and continue = identical. 203 KB, 0.3–1 ms. High.
- Create/destroy mid-match: `game.create`/`game.destroy` apply at step end, fixed order; body ids are the engine's (in state), not Jolt's; restoring rebuilds physics from scratch with the snapshot's bodies. Proof: rewinding before a create/destroy and replaying = same fingerprint; same snapshot via different histories = same physics. High.
- Not tested: multi-core physics.
- Cost: 500 objects 0.6–0.73 ms/step (1.36 ms on CI) of 16.7 ms.
- Jolt needs AVX2 (Deck has it). Build option. Low.

## Object values (12/11/2026). Med.
- Each object has `values` (name → number or text), fixed name order. Part of state: snapshot, restore, fingerprint.
- Lua: `game.value(self, name [, default])`, `game.set(self, name, value)` (nil deletes), `values = {...}` at creation. Behaviors stay stateless.
- Presentation (`light{}`, `beacon{}` fuel, `panel{}`, `icon{}`) only reads them.
