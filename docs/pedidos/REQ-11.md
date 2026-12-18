# REQ-11: Command, the rest (furniture, tower walkway, entrance, fixes)

What for: owner (18/12/2026): rebuild the Command like the reference only when every piece exists. REQ-10 kit covers walls/slabs/stairs/railings; this is what the reference pictures still need (`ProjetoFOB/game/references/visual_target/command_*.jpg`, look at them: double-height hall with mezzanine, lockers, map table, console desks with monitors; octagonal control room with a walkway around it; raised entrance). Same rules as REQ-10 (`docs/pedidos/REQ-10.md` Rules + Result conventions, `docs/ART_GUIDE.md`). Deliver to `inbox/REQ-11/`, sources `fonte/`, no downloads, no paid generation, headless `blender -b` (don't touch the owner's open scene).

Materials that light up: name the material `Light` (lamps, LED strips) or `Screen` (monitors); the engine will make them glow (manager's work). Everything else unlit.

## Items
**Furniture** (props: pivot bottom center, front −Z; ≤ 3 materials)
1. `SM_Base_Locker_Row`: 4 steel lockers, 1.6 × 1.9 × 0.5, olive. ≤ 300.
2. `SM_Base_Map_Table`: command table 2.4 × 0.9 × 1.4, olive base, top with a map (`Screen` material: lit). ≤ 200.
3. `SM_Base_Console_Desk`: desk 2.0 × 0.75 × 0.8 with 3 monitors (`Screen`) and keyboards; `SM_Base_Console_Desk_Corner` (90°); `SM_Base_Console_Desk_Tower` (fits one control-room side, 3.2 long, slightly curved or straight). ≤ 500 each.
4. `SM_Base_Chair_Office`. ≤ 300. `SM_Base_Desk_Office` 1.6 × 0.75 × 0.8 with one monitor. ≤ 250.
5. `SM_Base_Cabinet_File` 0.5 × 1.3 × 0.6; `SM_Base_Shelf_Metal` 1.2 × 2.0 × 0.5 with boxes. ≤ 250.
6. `SM_Base_Wall_Screen`: big wall map screen 2.4 × 1.4 (`Screen`), wall-mounted. ≤ 60.
7. `SM_Base_Ceiling_Light_Linear`: 1.2 m LED bar (`Light`), hangs from the ceiling, pivot at its top. ≤ 40.

**Structure still missing**
8. `SM_Base_Tower_Walkway`: grated walkway ring segment around the control room (one octagon side, 1.2 m out from the glass), railing on its outer edge; same pivot rule as REQ-10 tower pieces (octagon centre, k × 45°). ≤ 250.
9. `SM_Base_Tower_Door`: one control-room side with a door opening 1.0 × 2.1 (to the walkway) instead of the window. ≤ 100. And `SM_Base_Glass_Tower_Door` (its glass above the door, if any).
10. `SM_Base_Tower_LED`: the light strip along the tower roof edge as its own piece (`Light` material), one side; octagon pivot rule. ≤ 20.
11. `SM_Base_Steps`: concrete entrance steps, 2 m wide, rising 0.6 m in 3 steps (to a platform), pivot at the bottom front edge corner like a wall; `SM_Base_Platform_Edge` 2 m of platform edge with a curb. ≤ 80.
12. `SM_Base_Ladder`: steel wall ladder with hoops, 3 m, to reach the roof. ≤ 200. `SM_Base_Roof_Hatch` 1 × 1. ≤ 100.
13. `SM_Base_Mezzanine_Edge`: fascia for a mezzanine slab edge (2 m, 0.4 high), sits under a `Railing`. ≤ 30.

**Fixes (REQ-10)**
14. `SM_Base_Sign_C01`: letters must read from the front (−Z); today they read from +Z (mirrored).

Done when: all in `inbox/REQ-11/`, vitrine run on each, `## Result` appended here (sizes, pivots, light/screen positions).

## Result (18/12/2026, all 14 items)
Files `inbox/REQ-11/` (21 FBX + PNG beside). Scripts `fonte/req11_kit.py` (blender -b; imports copied `req10_kit.py`/`prop_kit.py`), `fonte/req11_textures.py` (numpy), `fonte/REQ-11_kit.blend`, vitrine photos `fonte/vitrine/<piece>/`. Checker 0 problems (size, tris, visible coplanar overlaps). Headless, owner's Blender untouched, no downloads.

**Textures**: new `T_Base_Olive` (+_N/_R; T_Base_Metal recoloured, 1 m), `T_Base_Screen` (1024 atlas, no _N/_R: v .4-1 tactical map; v 0-.4 six monitor tiles). Copies of REQ-10 `T_Base_Metal/Steel/Grate/Concrete_Wall/Concrete_Floor` beside (identical, for vitrine). Lit materials named exactly `Light` and `Screen` (Screen has the atlas as colour image).

**Furniture** (pivot bottom centre, front -Z; tris / size X x Y x Z):
- `Locker_Row` 146, 1.6 x 1.9 x 0.5 (Metal + dark). `Map_Table` 68, 2.4 x 0.9 x 1.4; Screen face 2.24 x 1.24 flat at y 0.86 centred (4 cm dark rim around).
- Monitors (all desks): screen 0.53 x 0.31, centre = monitor foot + (0, 0.29, -0.006). `Console_Desk` 158, 2.0 x 1.21 (top 0.75) x 0.8; screens at (-0.64 / 0 / 0.64, 1.04, 0.21), outer ones turned 12 deg inward. `Console_Desk_Corner` 68, 0.8 square, backs +Z/+X, one monitor at 45 deg, screen ~(0.15, 1.04, 0.15); place desk A at P, corner at P+(1.4,0,0), desk B at corner+(0,0,-1.4) front facing -X. `Console_Desk_Tower` 146: tower pivot rule (octagon centre, k x 45 deg, like Tower_Window), trapezoid back r 3.68 / front r 2.88; screens at (-0.95 / 0 / 0.95, 1.04, 3.49).
- `Chair_Office` 252 (seat 0.5, backrest +Z). `Desk_Office` 128, 1.6 x 0.8, screen at (0, 1.04, 0.17). `Cabinet_File` 172, 0.5 x 1.3 x 0.6. `Shelf_Metal` 170, 1.2 x 2.0 x 0.5 (steel, cardboard, olive crate).
- `Wall_Screen` 12: pivot centre of the back, 2.4 x 1.4 x 0.06; Screen face 2.32 x 1.32 centred, z -0.063.
- `Ceiling_Light_Linear` 28: pivot on the ceiling; Light face 1.2 x 0.1 underneath at y -0.36 (centre (0, -0.36, 0)).

**Structure** (tower pieces: pivot octagon centre at tower floor, side facing +Z, turn k x 45 deg):
- `Tower_Walkway` 80: grated deck r 4.0..5.15 top y 0 (= tower floor), edge beam/toe plate 5.15..5.2 (to y 0.1), railing on r 5.175 (posts at middle and +X corner, rails corner to corner), 2 brackets down to y -0.6.
- `Tower_Door` 74: replaces one Tower_Window; clear door x -0.5..0.5, floor to 2.1, posts 0.1, transom bar 2.1..2.18; waist wall + sill on both sides, same head band and +X corner post. `Glass_Tower_Door` 36: side panes (y 1.0..2.85) + transom pane (2.18..2.85), same plane as Glass_Tower. No leaf made: `SM_Base_Door_In` is 1.0 x 2.1 (wood) if one is wanted.
- `Tower_LED` 6: pivot = Tower_Roof pivot (octagon centre at roof bottom, i.e. tower floor + 3.0), strip on r 4.6..4.625, y 0.005..0.06, x +-1.91 (outer face Light).
- `Steps` 24: 2 m (x 0..2), 3 x 0.2 rise, treads 0.3, up toward -Z; pivot bottom front corner, back at z -0.9. `Platform_Edge` 18: x 0..2, top 0.6, 2 m deep (z -2..0), coping 0.12 high 5 cm proud (to z 0.05); steps' pivot = edge pivot + (0, 0, 0.9). Interior of the platform: not a piece (Floor slabs / ground fill).
- `Ladder` 168: wall-mounted, pivot on the wall at bottom centre, stiles 0.2 off the wall to -Z, 3.0 m, rungs every 0.3 from 0.15 (stacks), hoops at 1.0/2.0/3.0 + 3 cage bars.
- `Roof_Hatch` 72: closed, concrete curb 1.2 x 0.3 + steel lid, no hole (no roof slab has a 1 m hole), pivot bottom centre.
- `Mezzanine_Edge` 20: x 0..2, y -0.35..0.05, 5 cm steel plate in front (-Z) of edge line z 0; slab toward +Z (SM_Base_Floor same pivot); Railing on line z 0.
- `Sign_C01` 136 (fix): letters mirrored, read from -Z (checked in vitrine front photo).

**Differs**: `Console_Desk_Tower` back 3.05 not 3.2 (3.2 doesn't fit inside the 3.7 inner radius; trapezoid so desks can line adjacent sides). Ladder cage from 1.0 (not 2.2) so stacked ladders have a continuous cage. Hatch decorative (closed, no hole). Desk heights with monitors 1.21.
Accepted 18/12/2026 (Claude): pieces in ProjetoFOB/assets/base; Command rebuilt from them (tools/models/command_layout.py).
