# Slice 2 plan: build a base with limits, invade a base from a file (approved 11/12/2026)

Vision: `visao-bases.md`. Lives in the Fatia1 repo (it is the game). Slice-1 step C (mission) is absorbed: invading = get the keycard, leave by the lot edge.

## Decided (owner, 11/12/2026)
- **Lots:** every player starts with one lot; more resources buy more lots (one base each). Player never edits terrain; terrain is the same for everyone. Start: flat square lot.
- **Objectives:** a list. One mandatory default (keycard + leave by the edge); the builder may add others. Invader picks one or tries several at once. Slice 2: only the default, but the file holds a list.
- **Fail until combat exists:** being seen (alarm, state 2) = invasion failed. Needs test tools first (step 0). Revisited at step D (combat).
- **Dev bases:** the game ships bases made by the owner (themed, events). Event bases later need a server.
- **Grades:** C/B/A multiply soldier stats: speed, sight range, notice time, hearing. Defaults C ×1, B ×1.15, A ×1.3 (speed C 2.5 → A ~3.3); knobs in the panel.
- **Beatable rule:** a base is valid only if a path exists from the lot edge to the keycard (navmesh + crossings). Without it, a wall ring makes an unbeatable base.
- **Proof of win** (owner, 11/12/2026): a base counts as beatable only after a real win with every match test switch off (`state.switches` all false for the whole recording). Builder must beat own base to publish; the winning recording is saved as proof (replay checks it).

## Steps (each shippable, owner tests by playing)
0. **Test tools** (owner): freeze all enemies (toggle); show each soldier's sight cone and hearing radius (toggle, any time, game and editor). Engine: debug drawing of game-declared shapes; game says which values are cone/radius.
1. **Base file** (engine): data-only text `.base` (version; lot size; pieces archetype/x/y/z/yaw; patrols with points, waits, grade; objectives list (default: keycard spot + exit edge); entry edge). Strict C++ reader/writer, clear errors, migration by version. Fatia1 test area → `bases/base_0.base`. Tests: round trip, bad lines rejected, Lua never run.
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
