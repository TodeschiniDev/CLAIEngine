# Game vision: stealth + player bases (owner, 11-15/12/2026)

Working name ProjetoFOB (final name open). Stealth like MGSV forward bases. **Invading is the main gameplay: every system must motivate it; staying home never pays more than invading.**

## Decided
- **Setting:** isolated region, rare ore that alters the human body, no country in control. Armed groups take a lot each and spy on each other. Not only military: the base lives on its own. First landscape: cold valley, few pines.
- **Two factions**, same strength and buildings; colors, emblem, uniform differ. One side much fuller -> recruiting opens only for the smaller. Claude's numbers: closes past ~60%, change side each season; any base may be invaded, only the rival's gives season points.
- **Lots, not open world.** Relief is fixed, same for everyone, player never edits it. No longer flat (replaces 11/12).
- **Two ways to build:** modular (towers with searchlight, guard posts, fences, walls, routes, soldiers) + ready-made buildings deployed and upgraded by level (`predios-da-base.md`). Starts small.
- **Resources from the base's own buildings** + studies stolen from others.
- **Being robbed:** part of the stored resources up to a cap; never buildings or levels. Studies are copied, owner keeps them. Cap reached: base stays open, only studies can be taken; invader sees it before going in. Friend bases and own base: training only, nothing taken.
- **Study in parts:** 1/10 per infiltration (knob). Claude's additions, not refused: first upgrade 3 parts; must leave alive; bonus unseen; same building gives another part only after its owner upgrades it or some days pass; study reaches up to the level of the invaded building; slower way by own research.
- **Seasons** (Path of Exile style): at the end all goes to the player's main; restart in the new season if he wants. Claude: season base becomes one more lot of the main; launch with main only, seasons when there is public.
- **Money:** game sale + cosmetics, no pay-to-win. Cosmetics never change shape, collision, light or hide things; "standard look" option for the invader; emblem maker first, own images only with moderation.
- **Base = data file**, never Lua; validated on load (budget, limits). Soldier grades C/B/A.

## Online (nothing built)
- Steam first: holds the base files; publish and choose target inside the game. Server only when trust demands it (real cheating, season prizes), not by number of bases.
- Read in Steamworks docs 15/12/2026: leaderboards no player limit, one entry each, can attach a file; Workshop query 50 per page, EULA overlay to publish, family-shared copies cannot publish; no item limit stated; Inventory Service sells items without own server. **Prove with a real test first.**
- Loss without server (idea): invader publishes the recording, owner's game replays it and applies the loss.
- Dropped: pulling bases from who is online (punishes being online, empty at launch).

## Open
- How production counts time (play × clock of a server).
- Who attacks the base offline (Claude: attacks made by the game).
- Final name.

## Shape of the buildings (owner, 16/12/2026)
- Not square and symmetric boxes; not turned wings either (odd angles are unlikely in a military design). Right angles (eight-sided towers fine), interest from the vertical: stacked blocks, towers, offset volumes.
- **Command, second blocks (owner approved rooms and size, 16/12/2026; waiting his verdict in the game):** `ProjetoFOB/game/buildings.lua`, `building/Comando`, ~30 × 23 m + portal, three floors (0.1 / 4.5 / 8.5). Hall of operations two floors high with gallery; radio and security left, the commander over security; technical room right with its own door; service behind with the stairs; top: eight sides, open all around (the base is commanded from there), walkway, the intel. Ways in: front, back, technical door, radio windows; ways out from above: commander's window -> radio roof. Lab map at -22, 34. The valley still has the first one ("Comando 2"): he swaps it.
- **Third round (owner, 17/12/2026: "much better"):** toilets (upper service, three stalls); the stairs come up inside the command room, no open air on the way (security). Room grown to 14 m across (middle at z 2.5, over hall and stairs), walkway 17 m around it, its door in front. On the lab map; the valley has the round before: he swaps it.
- **Stairs = one piece** (`block_stairs`, `block_stairs_open`; `archetype { stairs = true, under }`, `stairs.h`): steps in the picture, a ramp for bodies, shots and path map, up toward +z. Owner: climbing was "clunky"; measured walking up: in the air 361 of 441 steps, speed down to 0; now 0 and steady. Step 0.19 x 0.27 m, hole in the floor above to 2.2 m of headroom. Feet do not bend to each step (no foot IK). Painting not on stairs. Low.
- Intel = `base/SM_Base_Study` (mission.lua): a map with it wants it, not the keycard.
- Verdict on the first blocks (owner, 16/12/2026): more inner space (many NPCs walk freely), more imposing, each room with its own purpose.
- Later: sabotage radio (no reinforcements), lights off at the technical room, the hall map shows routes.
- Ceiling lamps are on by day too (`night = false`), or inside cannot be judged.
- Dorms: simple and functional.
- **Dorm, first blocks (17/12/2026, waiting his verdict in the game):** `ProjetoFOB/game/dorm.lua`, `building/Dormitório`, 20 x 10 m + 1.2 m of beds out over the front + fire escape on the right. Owner 17/12: porch 2 m deep (was 1.4), toilets face the stall door, loose partition out, 3 open showers on the back wall. Below (0.1): beds left (8 bunks, lockers back to back in the middle = cover), middle entrance front and back with the stairs, right uniforms (lockers, 2 uniforms = the disguise spot) and toilets (3 stalls, sinks, shower), loop through all. Above (3.5): beds (8 bunks, 2 tables), the stairs' block 1 m higher, terrace on the right with a fire escape to the yard. Ways in: front, back, windows of the beds, fire escape. Furniture = modeler's models (REQ-07). Helpers moved to `blocks.lua`. Lab map at 17.5, 58. Valley has the old one: renew works by name (guessed spot: check direction).
- Climbing does not drop down: crossing needs ground on the other side at the same height (a terrace's low wall cannot be jumped off). Hence the fire escape.
- **Greenhouse, first blocks (owner 17/12/2026: L, one building, research lab between the arms, tank where Claude likes; approved in the game 18/12/2026):** `ProjetoFOB/game/greenhouse.lua`, `building/Estufa`. Lab 8x8 in the corner (5.4 m, tank on its roof; study desk empty: SM_Base_Study = mission intel), tunnels 5.5 wide off its right (16 m) and back (12 m): low wall 0.9, sides rolled up to 2.3 (see in, vault anywhere), stepped arch to 5.2, planters both sides with 1 m gaps, sleeping plant in a room at the back tunnel's end. No transparency yet: semi-transparent plastic later with the art. Lab map at -10, 86 (no power: pole too near the road). Liked before: Command E. Mine, depot: not chosen.
