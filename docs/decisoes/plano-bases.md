# Slice 2 plan: build a base with limits, invade a base from a file (draft 11/12/2026, awaiting owner)

Vision: `visao-bases.md`. Lives in the Fatia1 repo (it is the game). Slice-1 step C (mission) is absorbed: invading = get the keycard, leave by the lot edge.

## Proposed defaults (owner approves or changes)
- **Lot:** flat square plot, fixed per tier (e.g. 40 m → 60 m → 80 m), placed on a flat spot; terrain not part of the base. Small fair files.
- **Fail until combat exists:** being seen (alarm, state 2) = invasion failed. Revisited at step D (combat).
- **Grades:** C/B/A multiply soldier stats: speed, sight range, notice time, hearing. Defaults C ×1, B ×1.15, A ×1.3 (speed C 2.5 → A ~3.3); knobs in the panel.
- **Beatable rule:** a base is valid only if a path exists from the lot edge to the keycard (navmesh + crossings). Without it, a wall ring makes an unbeatable base.

## Steps (each shippable, owner tests by playing)
1. **Base file** (engine): data-only text `.base` (version; lot size; pieces archetype/x/y/z/yaw; patrols with points, waits, grade; keycard spot; entry edge). Strict C++ reader/writer, clear errors, migration by version. Fatia1 test area → `bases/base_0.base`. Tests: round trip, bad lines rejected, Lua never run.
2. **Rules** (game Lua, engine checks): `catalog{}` (piece costs, soldier cost per grade), `tiers{}` (budget, lot size, max soldiers, allowed grades). Engine validates a base against them; report says what breaks ("12 soldiers, tier allows 8"). Beatable-path check.
3. **Soldier grades:** patrol has `grade`; soldier brain reads stats through grade multipliers; editor patrol window picks grade.
4. **Builder mode** (player-facing editor): only catalog pieces, budget bar, lot bounds, limits enforced live, place routes and keycard, save `.base`. Starts as the editor with a "base" filter; simplify by use.
5. **Invade:** start menu "Invadir base" lists `bases/*.base`; match built from file on an empty lot; player at the edge; win = keycard + edge; fail = alarm (for now); result screen.
6. **Replay for the base owner:** the invasion recording saved next to the base; watch it. (Engine already records; needs file + viewer entry.)

## Not in this slice
Resource earning and invaded-owner gain/loss (OPEN), network/server/signing, combat (slice-1 D), interiors, night.

## Risks
- Builder UI is the big cost; keep it the editor + filters first.
- Two formats (`placed.lua` for the owner's levels, `.base` for bases): keep the editor able to write both; one reader per format.
- Engine version vs base version: migration from day 1.
