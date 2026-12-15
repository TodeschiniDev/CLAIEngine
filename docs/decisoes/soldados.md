# Soldiers and perception (stealth slice, step A)

Decided 10/12/2026 (owner: start step A, gameplay before visuals).

## Engine × game
- **Engine (C++):** stores routes, makes one soldier per route, answers "how much does he see?". No game rules.
  - Routes drawn in the editor (**Patrol** tool, key 5), one file each: `game/patrols/<name>.patrol` (`point x z [wait s]`). In the level fingerprint.
  - `patrols { archetype, behavior, height, radius }`: each route gets a character named after it at its first point. New/changed/deleted route updates the soldier live.
  - `game.patrol(self)`: route points. `game.sight(self, target, range, angle, dx, dz)`: 0–1, target's head and chest inside cone and range, one physics ray each (walls, ground, pieces block; low wall hides chest only). Deterministic.
  - `indicator { value, height, colors }`: ball over the head colored by value. Value `facing` (rad): where a still body looks.
- **Game (ProjetoFOB `soldier.lua`):** the brain, numbers as knobs.
  - `alert`: 0 patrol, 1 suspicious (yellow, goes to look), 2 alert (red, chases, calls those within 30 m), 3 search (orange, around last place, then back). Combat states: `combate-soldados.md`.
  - Suspicion 0–1: rises while seeing (`furtividade.md` timing), falls without. Hears the player's `noise`. Light: `noite-e-luz.md`. Stone/bulb distraction: `pedra.md`.
- Reverse: Low.

## City paths (A2, v0.9.33)
- `navigation{}` navmesh built from the world as physics has it: terrain (same grid), sidewalks, static pieces (rotated collision boxes or exact triangles). Has a center (`x`, `z`) + size: a square, not the whole world.
- Editor rebuilds it when a piece, road or terrain changes (~0.2 s for ProjetoFOB's 220 m). Soldiers excluded (movable).
- Soldier walks by `game.heading`; off-mesh straight line. Stuck 2 s = gives up that point.
- ProjetoFOB: `navigation { x = 20, z = 0, size = 110, radius = 0.35, height = 1.8, step_height = 0.4, cell = 0.3 }`.
- Bigger than one square (tiled navmesh streamed like terrain): when the city grows.
