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
- To think about later (owner note 17/12/2026): recreation buildings and training ones, e.g. a shooting range. Not planned yet.

## Generator design (owner, 17/12/2026; blocks: ProjetoFOB `game/generator.lua`, lab map at 32, 30; waiting his verdict in the game)
- Grows to ~14 x 12 m reserved (was 8 x 8): machine hall 9 x 8, 4.2 m high, machine in the middle (cover); control room with own side door, the lights switch + panel + power study (desk under the inner window to the hall); electric room behind it (2 cabinets, door to hall: loop). No tall chimney (owner: looks like coal): two diesel exhaust pipes (`SM_Base_Chimney`) from the machine through the hall roof, top ~6 m. Back yard, 2 m wire fence, diesel tank + transformer (cover), cables out. Ways in: big front door, back door, control side door, windows.
- Switch cuts only some buildings, not the whole base. Command may have its own generator (important building).
- Base owner links buildings to the generator. Invader reads it two ways: thick floor cables from generator to each fed building + wall panel in the control room showing the fed buildings.
- Lights back: a soldier walks to the switch and turns it on (invader knows where he goes). Lamp posts of fed buildings go dark too; tower searchlights do not (own battery).
- Running machine hides steps near it (~8 m); off = silence.
- Diesel tank explodes by shots: later, not now.
- Levels 1 and 2 (17/12/2026, blocks, `Gerador1`, `Gerador2`; level 3 = `Gerador`): L1 trailer under a tarp on posts (modeler camo net hangs to 1.5 m: not walkable), switch on a board, barrels; L2 closed machine room + switch booth right, tank behind. Same front door, machine spot, switch front right. Building names without spaces (editor command splits). Next (owner): editor tool to link buildings + floor cables. Command own generator: noted only.
- Power network (owner 17/12/2026, v0.9.105; replaced the v0.9.103 building-to-generator cables): lines of poles (fence kind "cable"); a line from any pole joins its network; a building is on it when a pole is within 5 m of its connection point (`block_power_point`, yellow box on a wall; older placed buildings without one: their sides). Without a running generator on its network a building has no power: lamps dark (power.lua). Engine `power_grid.*`, `edits_cables.cpp`, `game.linked`. Editor: building tab "Energia: rede de X / sem energia", "Ligar à rede de...", "Tirar fios"; Muros "Cabo de energia": choose a pole, click ground = new line from it; dragging a pole takes the lines starting there. New/copied building links to the nearest network; moved building takes its poles. Next (owner): what needs power per building; later power as a resource; own power (Command) undecided. Cutting a cable: idea only. Rules (owner 17/12/2026, v0.9.107): 4 connection points per building, one per side, placed by Claude in each recipe (owner checks); not made in the world: the line's maker puts a yellow box + drop wire at the one reached (POWER_NEAR 3 m); a building takes power at one only (editor: all 4 yellow until one is reached, then only it, green). Every line reaches a generator (new line starts at a powered pole/building; edit leaving lines loose refused). No pole within 1.5 m of a road or sidewalk edge (red X in the editor; auto lines slide away). `edits_cable_rules.cpp`.
- Power users (owner 17/12/2026, v0.9.109): `SM_Base_Lamp` = a pole of the line it stands in (point within POWER_JOIN; no pole made, wire to its top; road rule waived; moved lamp takes the point); no line = dark. Guard post (building) unpowered: button dead ("Portão sem energia"), leaf stays; soldier opens by hand (GATE_HAND 9 s), nobody shuts it. Buildings: lights only until resources. Extra generator for fence lamps: player's choice, costs (stage 4).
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
