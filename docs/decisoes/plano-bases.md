# Slice 2 plan: build a base with limits, invade a base from a file (approved 11/12/2026)

Vision: `visao-bases.md`, buildings: `predios-da-base.md`. Lives in the ProjetoFOB repo (was Fatia1, 15/12/2026) (it is the game). Slice-1 step C (mission) is absorbed: invading = get the keycard, leave by the lot edge.

## Decided (owner, 11/12/2026)
- **Lot size and new maps (owner, 18/12/2026):** lot 500 x 500 m ("if too much, change later"; bases will grow; fixed terrain, so a big varied lot is where players differ: plateau, slope, gully, rocks, flat). Maps ~1100 x 1100 m: lot, ~100 m approach, scenery; edge = hills (not sea), invisible stop. Valley stays as is. Risk: soldiers' path map over ~700 x 700 m (valley 124 x 124, ~30x): whole rebuild on each edit likely too slow -> rebuild only the changed tiles (medio), measure first. Shrinking later: bases outside the new lot must move (medio). **Done 18/12/2026:** maps canyon (dry canyon) and forest (forest, river, 3 fords, pond, clearings) by `ProjetoFOB/tools/make_wild.py` (ground shapes = sculpting, editor owns them); engine `terrain{ edge = "hills", rim, flat_props }`, `keep_inside`. Measured path map: 500 x 500 m ~10 s to build, ~700 m fails (single tile): maps cover middle 240 m only. Tiled path map done 18/12/2026 (owner yes; v0.9.118): 128 m pieces, built in parallel, rebuilt only where input changed; canyon/forest cover 700 m, open in ~2.5 s. **Owner 18/12/2026, done v0.9.119:** open a map from the editor (top bar Mapas e bases); several bases per map: `<map>/bases/<name>.base` + `bases/atual.txt` (old base.base -> bases/Base 1.base at first save); editor base_open (undoable), base_new (same lot/entries/border, empty), base_copy, base_rename, base_delete (-> bases/apagadas); invasion menu map > base > entry.
- **Lots:** every player starts with one lot; more resources buy more lots (one base each). Player never edits terrain; terrain is the same for everyone. Lot in steps with ramps (`predios-da-base.md`).
- **Objectives:** a list. One mandatory default (keycard + leave by the edge); the builder may add others. Invader picks one or tries several at once. Slice 2: only the default, but the file holds a list.
- **Fail** = death only (combat exists; seen is not failure; owner OK 15/12/2026).
- **Dev bases:** the game ships bases made by the owner (themed, events). Event bases later need a server.
- **Grades:** C/B/A multiply soldier stats: speed, sight range, notice time, hearing. Defaults C ×1, B ×1.15, A ×1.3 (speed C 2.5 → A ~3.3); knobs in the panel.
- **Beatable rule:** a base is valid only if a path exists from the lot edge to the keycard (navmesh + crossings). Without it, a wall ring makes an unbeatable base.
- **Proof of win** (owner, 11/12/2026): a base counts as beatable only after a real win with every match test switch off (`state.switches` all false for the whole recording). Builder must beat own base to publish; the winning recording is saved as proof (replay checks it).

## Steps (order agreed 15/12/2026: invade before builder; each shippable, owner tests by playing)
Step 0, test tools: done. Before step 1: valley terrain + first base in blocks, to walk in and measure.
1. **Base file** (engine): data-only text `.base` (version; lot size; hour; loose pieces archetype/x/y/z/yaw, lamps included; buildings type/level/x/z/yaw; patrols with points, waits, grade; objectives list; entry edge). Strict C++ reader/writer, clear errors, migration by version. Building = group of pieces per level, made by the owner in the editor, shipped with the game: file names it, never holds its pieces. Player's stock lives in his save, not here. ProjetoFOB test area -> `bases/base_0.base`. Tests: round trip, bad lines rejected, Lua never run.
   **Done 18/12/2026** (`base_file.h`, `edits_base.cpp`): file is `<map>/base.base` (versions, watcher, editor save like patrols/), not `bases/`; base_0 = valley (owner: it has the buildings). Lot = rectangle (`base_lot` editor command); on it everything but `nature/` is the base's, outside stays placed.lua. Coordinates from lot middle. Building changed by the owner (pieces moved/taken, older version) -> written as its pieces `in <group>`, never lost; valley: Gerador1, 4 Guaritas so. Valley lot 140 x 186 at 24, 44 (grew past 80 x 80: mine, command north). Patrol `grade` stored, not used yet. Step 2 lists maps with base.base.
2. **Invade:** menu "Invadir base" lists `bases/*.base`; match built on an empty lot; player at the edge; win = objective + edge; fail = death; result screen.
   **Owner 18/12/2026:** entries chosen by him in the editor; leave = get far enough, he draws the border; editor off while invading. **Done 18/12/2026** (`invasion.h`, `app/invasion_play.h`, editor tool Invasão `invade_tool.cpp`): base.base `entry x z` lines + `border` loop; pause menu Invadir base -> maps with base.base -> entry (side shown); engine input `invade <n>` (player -1: replay repeats it) puts player at entry, switches cleared and ignored all match; editor refused; win = objective + out of border (`game.border_left`; no border = old circle); finish: again / leave invasion / quit; recording kept `recordings/invasao_<map>_<date>.txt`. Not yet: other people's bases on an empty standard lot (no standard lot terrain; see COBERTURA ground work), camera facing in at start, border drawn in the match.
3. **Three owner bases**, very different, made in today's editor; 2-3 outside people play. Is invading fun?
4. **Economy and rules:** resources, building levels, production, upkeep, save; `catalog{}` costs, limits, grades C/B/A; engine validates a base and says what breaks; beatable-path check.
5. **Builder mode** (player-facing editor): modular catalog + deploy/upgrade buildings, budget, lot bounds, limits live, save `.base`.
6. **Being invaded:** proof of win, loss with cap, replay for the base owner.

## Not in this slice
Network/server/signing, drivable vehicles and aircraft (hangar, airstrip = scenery), detailed interiors.

## Risks
- Builder UI is the big cost; keep it the editor + filters first.
- Two formats (`placed.lua` for the owner's levels, `.base` for bases): keep the editor able to write both; one reader per format.
- Engine version vs base version: migration from day 1. File has fields for season, faction, look.
