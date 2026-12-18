# REQ-10: Base concrete building kit (the whole Command, inside and out)

What for: owner (18/12/2026): "a complete building now". The Command in the reference pictures (`docs/decisoes/alvo-visual.md`; pictures in the owner's folder, ask the manager) is a 2-floor cast-concrete building with an octagonal glass control room on top, metal stairs and rails. Today it is plain blocks (map `vitrine`). Make a modular kit the manager assembles into the Command (and later the other level-3 buildings: Dorm, Depot...). Read `docs/ART_GUIDE.md` first (grid, pivots, triangles, export).

## Rules
- Folder `base/`, names `SM_Base_<Piece>`. Building grid as ART_GUIDE §: 2 m wide, **3 m per floor**, 90° turns; pivots on the corner on the grid like the City Kit walls (outside to +Z, the piece runs from the pivot along +X); props: pivot bottom center, front −Z; wall-mounted: center of the back.
- Wall thickness 0.30. Floor/ceiling slab 0.20 (top of slab = floor level, so floors at 0, 3, 6 m).
- Realistic, prototype quality, fast and swappable. One shared texture set for the kit (items 1–3) + `T_Base_Metal`/`Steel` already there. ≤ 6 materials per piece.
- No downloads, no paid generation: model and texture in Blender (procedural, baked).
- No words except the code "C-01".
- Glass is never part of a model (it would block the soldiers' sight): openings stay open; glass panes are separate pieces (item 14) the engine draws see-through.
- Collision: up to 16 boxes per piece; openings must stay open in the collision (doors walkable, windows vaultable when the glass is gone).
- Stairs: the engine walks stairs as a ramp; the collision of a stair piece is one slanted box (or few), steps only in the look.

## Items, in this order (deliver in batches; report after each batch)
**Batch A: surfaces** (tileable, 2048, color + `_N` + `_R`)
1. `T_Base_Concrete_Wall`: cast concrete, form-tie holes, panel joints every 2 m horizontally and 3 m vertically (lines up with the grid), light rain stains.
2. `T_Base_Concrete_Floor`: smooth interior concrete floor, a few scuffs. And `T_Ground_Concrete_Slab`: yard slabs 2 × 2 m with joints.
3. `T_Ground_Asphalt`: worn dark asphalt, fine aggregate, few cracks; `_R` lower where water would stay.

**Batch B: structure**
4. Exterior walls 2 × 3 m: `SM_Base_Wall`, `SM_Base_Wall_Window` (opening 1.6 × 1.5, sill at 0.9), `SM_Base_Wall_Window_Wide` (4 m piece, opening 3.2 × 1.5), `SM_Base_Wall_Door` (opening 1.2 × 2.2), `SM_Base_Wall_Door_Double` (4 m piece, opening 2.4 × 2.5), `SM_Base_Wall_Corner` (outer corner post), `SM_Base_Wall_Half` (1 m). Window/door openings with a dark metal frame and sill lip built in. ≤ 300 each.
5. Interior walls 2 × 3 m, 0.15 thick, plaster both sides: `SM_Base_Wall_In`, `SM_Base_Wall_In_Door` (opening 1.0 × 2.1, frame). ≤ 150.
6. `SM_Base_Floor` slab 2 × 2 × 0.2 (top concrete floor, underside = ceiling), `SM_Base_Floor_Stairwell` (2 × 4 with the stair hole), `SM_Base_Roof_Parapet` (2 m, 0.9 high, on the roof edge, with coping), `SM_Base_Roof_Parapet_Corner`. ≤ 150.
7. `SM_Base_Column` 0.4 × 0.4 × 3, `SM_Base_Beam` 2 m long 0.3 × 0.4. ≤ 60.
8. `SM_Base_Stairs_Concrete`: interior flight, one floor (3 m rise) over 4.5 m run, 1.2 wide, with a metal handrail on the open side; `SM_Base_Stairs_Landing` 1.2 × 1.2. ≤ 400.
9. `SM_Base_Stairs_Metal`: exterior steel stair, 3 m rise, 1.0 wide, grated treads, rails both sides; `SM_Base_Landing_Metal` 1.2 × 1.2 grated, on posts. ≤ 600.
10. `SM_Base_Railing` metal parapet/handrail 2 m × 1.1 (posts + 3 rails), `_Corner`, `_Corner45`; `SM_Base_Balcony` grated walkway 2 m × 1.2 on brackets, to hang off a wall. ≤ 250.
11. `SM_Base_Door` single door leaf 1.2 × 2.2 (steel, small window opening without glass), `SM_Base_Door_In` 1.0 × 2.1 (wood); hinge at the pivot so the engine can swing it later. ≤ 150.

**Batch C: control room (octagonal tower top)**
12. Octagon 8 m across: `SM_Base_Tower_Window` (one side panel, full-height opening between waist wall 1.0 and the roof, frame), `SM_Base_Tower_Roof` (overhanging cap, flat, room for a light strip along its edge), `SM_Base_Tower_Floor`. Sides meet exactly at 45°. ≤ 400 each.

**Batch D: details**
13. `SM_Base_Door_Canopy` 3.4 × 1.4 with two posts and two downlights (unlit); `SM_Base_Cornice` 2 m trim + corner; `SM_Base_Sign_C01` 1.2 × 0.5; `SM_Base_Banner` red 0.8 × 2.4 with white diamond; `SM_Base_Wall_Light`; `SM_Base_AC_Unit`; `SM_Base_Antenna_Mast` (lattice, 6 m). Limits as similar REQ-09 pieces.
14. Glass panes (thin box, no texture needed; the manager sets them see-through): `SM_Base_Glass_1600x1500`, `_3200x1500`, `_Tower` (one tower side), 2 cm thick, sized to sit inside the frames.

Done when: each batch in `inbox/REQ-10/` (sources/scripts in `fonte/`), vitrine run on each piece (fits the 2 m grid: check the photos), `## Result` appended here per batch (what, what differs and why).
