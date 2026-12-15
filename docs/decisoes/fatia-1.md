# Playable slice 1 (small urban area)

Defined with owner 09/12/2026. Concrete target: each foundation enters only as far as this slice needs.

## What
Small urban area: owner-sculpted terrain, level on top built in the editor with the Studio city kit (`docs/assets.md`). Road, doors, keys, items, inventory, UI, area events, full flow (start, complete, win/lose, back to save).

## Direction: stealth (owner 10/12/2026)
3rd-person stealth (our names, characters, story, look; nothing copied). Small army-held city area, soldiers patrolling everywhere; enter, recover a secret, leave. Small area works as open world: many routes.
- Soldiers only (zombies deferred to another game).
- Seen: soldier raises alarm; others hunt; player may flee, hide until it drops, or fight. Loses only by dying (back to last save).
- Free approach: stealth and combat equal; combat must be good, not a punishment.
- Win (owner): take the card and leave through the area's edge alive.
- Order (replaced old stages 3–8; buildings, interiors, light later and only as the mission needs):
  - **A. Soldier and perception** (v0.9.32–33, `soldados.md`): editor patrol routes; sight cone (light and cover count), hearing; patrol → suspicious → alert → search → back; alarm calls neighbors.
  - Test area (10/12/2026, owner's `placed.lua` and `patrols/`): walled barracks (x -20..20, z 16..46), south gate, north gap, west door; target building in the middle (card on a box); barriers, dumpsters, crates; 6 soldiers. Every new step is tested there.
  - **B. Stealth player** (`furtividade.md`): walk slow, crouch, takedown (v0.9.34); stone distraction (`pedra.md`), cover (`cobertura.md`), visibility eye (`indicador.md`).
  - **C. Mission** (`missao.md`): card, exit, saves, win/lose.
  - **D. Combat** (`combate.md`, `combate-soldados.md`).
  - **E. Later:** night and light (`noite-e-luz.md`), more buildings, interiors (`predios.md`).

## Old stages 1–2 (done)
1. **Assets enter well** (v0.9.4): `kit { name = "city", folder = "city" }` makes each `.fbx` in `assets/city` archetype `city/<name>` (editor lists with search). Each material = a part with its image (by name beside the `.fbx`). **Box collision** (owner): editor builds ≤ 16 boxes from the model (5 cm cubes, gaps closed, openings kept) into `game/collision/<kit>/<piece>.col` (text, in git); sim reads only that, tests run without art. Rebuilt if model or `BOX_RULE` changes; hand-written file never replaced (`collision_mesh.h`). Sun shadows: 2048 px map, 40 m around camera target, soft edge; characters cast. Not yet: hand-tuning boxes in editor.
2. **The place**: `Fatia1` repo (engine submodule, Win×Linux CI), 2 m grid and 90° turn (v0.9.6), calm terrain + brush (v0.9.7), roads (v0.9.8, `estradas.md`), editor UI (v0.9.9–11). Pieces per area: deferred (matters only with a team).

## Out of the slice
- Drivable cars (road is scenery; kit cars are props).
- Chunked objects and saving in a big world: small area fits whole. New things (door, item, enemy) are born ready to "belong to a chunk".
