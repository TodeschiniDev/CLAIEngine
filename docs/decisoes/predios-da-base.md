# Base buildings (owner + Claude, 15/12/2026)

North (owner): each building answers what it gives the owner, what the invader does in it, how it changes the infiltration. Every interior always gives the invader two things: a part of the study of that building type + one help for the current infiltration.

All enterable; interiors structure only for now (no props). Level 1 = one floor. Reserved footprint = max level from the start, else upgrades run over walls and routes. Built of kit pieces shared by buildings and levels, not whole models. Blocks first, played and measured; modeler request after.

| Building (first base) | Footprint (m) | Owner | Invader takes | Help now |
|---|---|---|---|---|
| Command | 16x12 | unlocks other levels | keycard (main goal) | map with routes |
| Dorm (+ bathroom) | 20x10 | soldier limit | training | uniform disguise |
| Greenhouse | 20x10 | food | farming, food | plant that puts to sleep |
| Generator | 8x8 | power: how many buildings run | power | lights off |
| Mine | 16x16 | material | mining, ore; noise hides steps | explosive |
| Depot | 16x12 | keeps resources, limit | logistics, resources | ammo, gear |

Later: laboratory (genetics; injection), infirmary, radio (cut = no reinforcements), mess hall, workshop, hangar, heliport, airstrip (scenery until vehicles).

- Two stored resources only: food, material. Power = limit. Studies = unlocks.
- Look: 1 tents and containers, 2 prefab, 3 concrete.
- Idea not decided: unarmed workers who run to raise the alarm.
- **Depot, possible idea only (owner 17/12/2026: likes it, not decided whether to make):** shelves show the real stock; robbed base = empty shelves = less cover (see-through). How the invader takes resources: open.
- **Depot, first blocks (owner 17/12/2026 "pode montar" on Claude's drawing; approved in the game 18/12/2026):** ProjetoFOB `game/depot.lua`, `building/Depósito`, level 3 only. Hall 24 x 16 on a floor 1.2 m up (= dock height); dock in front with canopy, 4 m roll door, steps at its end (vehicle ramp later); office block front left, 2 floors (U 4.56), inner stairs, outer open stairs up the left side to its upper door; cold room back left (dark, back door + steps); wire cage back right (ammo/gear = block boxes); shelf rows food left / material right, a few empty. With stairs ~27 x 21 reserved. Engine cannot climb onto a 1.2 m ledge (vault only over thin ones): dock not climbable from the ground yet. Lab map at 52, -5.
- To think about later (owner note 17/12/2026): recreation buildings and training ones, e.g. a shooting range. Not planned yet.

## Generator design (owner, 17/12/2026; blocks: ProjetoFOB `game/generator.lua`, lab map at 32, 30; waiting his verdict in the game)
- Grows to ~14 x 12 m reserved (was 8 x 8): machine hall 9 x 8, 4.2 m high, machine in the middle (cover); control room with own side door, the lights switch + panel + power study (desk under the inner window to the hall); electric room behind it (2 cabinets, door to hall: loop). No tall chimney (owner: looks like coal): two diesel exhaust pipes (`SM_Base_Chimney`) from the machine through the hall roof, top ~6 m. Back yard, 2 m wire fence, diesel tank + transformer (cover), cables out. Ways in: big front door, back door, control side door, windows.
- Switch cuts only some buildings, not the whole base. Command may have its own generator (important building).
- Base owner links buildings to the generator. Invader reads it two ways: thick floor cables from generator to each fed building + wall panel in the control room showing the fed buildings.
- Lights back: a soldier walks to the switch and turns it on (invader knows where he goes). Lamp posts of fed buildings go dark too; tower searchlights do not (own battery).
- Power network, its users and rules: `energia.md`.
- Running machine hides steps near it (~8 m); off = silence.
- Diesel tank explodes by shots: later, not now.
- Levels 1 and 2 (17/12/2026, blocks, `Gerador1`, `Gerador2`; level 3 = `Gerador`): L1 trailer under a tarp on posts (modeler camo net hangs to 1.5 m: not walkable), switch on a board, barrels; L2 closed machine room + switch booth right, tank behind. Same front door, machine spot, switch front right. Building names without spaces (editor command splits). Next (owner): editor tool to link buildings + floor cables. Command own generator: noted only.
- Switch working 17/12/2026 (ProjetoFOB `game/power.lua`, engine v0.9.101: `off = "broken dark"`, `game.group`). Feeds: see Linking. Power study not on the desk yet: `SM_Base_Study` is the mission intel (F took it).

## First base (shipped with the game, offline)
- Lot 80x80 m + 40 m around to watch from. Fence starts ~50x50.
- Three steps joined by ramps: low 0 m (gate, depot, generator), middle +2.5 (greenhouse, dorm), high +5 (mine, command). Between steps: a wide watched way and a narrow hidden one.
- Around: road south, woods west (hidden), ravine east (hard, few guards), hill north (view, exposed).
- 6 soldiers.

## Made 15/12/2026 (ProjetoFOB `game/maps/valley`, blocks; `tools/make_valley.py`, once)
- Fence 76x78 m, not 50x50: the six reserved footprints do not fit in less. 3 m, climbable; gate south, holes west (woods) and east (ravine). Buildings on flat pads of the terrain; when the player places them freely, a foundation is needed.
- `test_valley.cpp`: by each way in the robot takes the card and leaves (soldiers frozen); every soldier does his whole route; every interior reachable; climbs the fence and enters by windows.
- Measured: the player walks up the 45-60 deg banks between steps as if flat (no slope limit); soldiers cannot (path map 45 deg). Ramps are optional for him. Owner to feel it; options: slower on steep ground, retaining walls.
- Owner's first play (15/12/2026): "already some infiltration feel"; camera bad indoors, wall vanishing, flicker, launched by the bank. Fixed `v0.9.73`:
  - Wall vanishing: culling took a box's size from its x side only; long thin blocks along z dropped (also from shadows). `Mat4::longest()`.
  - Flicker: mission area circle, filled, 6 cm over the terrain = floor top (6 cm). Now `gizmo { shape = "ring" }` (edge only); see-through shapes get a depth bias.
  - Bank: running up threw him 3.4 m over the top. `legs.lua`: `keep_down` (no rise without a jump), `jump` (does not add to the rise), `uphill` (speed along the slope). Now 0.3 m; test in `test_valley.cpp`.
- Doors are holes; pines are blocks; watch towers not climbed yet.

## Mine design (owner 18/12/2026, chose from Claude's two drawings; blocks not made yet)
- B, tunnel in a hill: rock mound of blocks (art later), dark walkable tunnel with a bend to the work face; vent shaft from the tunnel end up to the mound top = secret way in/out (no dead end). Portal at the mound foot; rails out to the yard. Not A (open shed over a closed shaft).
- Yard in front: crusher (noise hides steps near it, like the generator), ore piles (cover), office with the mining study.
- Explosives magazine apart, small concrete bunker inside its own fence (the explosive help).
- Timed blast: siren, then a blast deep in the mine; during it soldiers hear nothing (invader runs). Period, length: to tune.
- Open: vent shaft climb (engine climbs walls, not vertical shafts: ladder or stairs piece); footprint grows past 16x16 (reserve like depot); tower 7 m (`SM_Base_Mine_Frame`) over the portal or the yard; levels 1-2.
