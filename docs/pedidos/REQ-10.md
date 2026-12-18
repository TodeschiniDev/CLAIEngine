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

## Result (18/12/2026, all batches A-D)
Files `inbox/REQ-10/` (FBX + PNG beside); scripts `fonte/req10_textures.py` (python), `fonte/req10_kit.py` (blender -b, prop_kit), `fonte/req10_check.py` (assemblies, not deliverables), `fonte/REQ-10_kit.blend` (all pieces in a row), vitrine photos `fonte/vitrine/<piece>/`. All pieces: checker 0 problems (size, tris, visible coplanar overlaps). Made headless (`blender -b`), owner's open Blender untouched.

**A surfaces** (2048, color/_N/_R, procedural numpy over grain of CC0 ambientCG Concrete032/Road013A already in inbox/REQ-01; no download):
- `T_Base_Concrete_Wall`: covers **4 m (u) x 6 m (v)** = 2 x 2 cast panels; joints on u 0/0.5, v 0/0.5 (= x 0/2 m, y 0/3 m with UV metres/(4,6)); tie holes 3 x 4 per panel; rain stains from panel tops; slight tone per panel.
- `T_Base_Concrete_Floor` 4 m; `T_Ground_Concrete_Slab` 4 m (2 x 2 m slabs, joints on edges + middle); `T_Ground_Asphalt` 4 m (_R lower in hollows).
- Extra: `T_Base_Grate` (1024, 1 m, painted steel grating on solid plates: treads, landings, walkway). `T_Base_Metal`/`T_Base_Steel` copied from REQ-09 (same files).

**B structure** (tris; all base y 0 unless said):
- Walls (pivot start/floor/middle of thickness, like REQ-06; z -0.15..0.15, outside +Z, inside plaster): `Wall` 12, `Wall_Window` 116 (clear 1.6 x 1.5, sill 0.9; outside sill lip to z 0.21), `Wall_Window_Wide` 116 (4 m, 3.2 x 1.5), `Wall_Door` 72 (1.2 x 2.2), `Wall_Door_Double` 72 (4 m, 2.4 x 2.5), `Wall_Half` 12, `Wall_Corner` 28 (0.4 square, pivot ON the grid corner, covers the open quarter). Openings = clear size between the dark frames (frame 5 cm, z -0.05..0.08); concrete hole 5 cm bigger.
- `Wall_In` 12, `Wall_In_Door` 72 (1.0 x 2.1, cased frame): 0.15 thick, plaster both sides.
- `Floor` 12 (2 x 0.2 x 2, top y 0, corner pivot +X+Z; top floor texture, underside plaster); `Floor_Stairwell` 28: **4 (X) x 2 (Z)**, hole x 0.6..4.0, z 0..1.5 (open to the wall side and the x=4 end); `Roof_Parapet` 44 (0.9 with coping, sits on the last wall); `Roof_Parapet_Corner` 72 (pivot on corner, on top of Wall_Corner).
- `Column` 28 (pivot bottom centre), `Beam` 20 (top at y 0, place at 2.8).
- Stairs: pivot at the **TOP end** of the flight (on the grid line where it meets the upper floor), flight goes down to -X, width starts at z 0.15 (against the wall face). `Stairs_Concrete` 218 (18 x 0.167 over 4.5, 1.2 wide, handrail open side); put its pivot on the stairwell slab corner (4, 0, 0) one floor lower: headroom >= 2.0 m. `Stairs_Landing` 12 (1.2 slab, top y 0). `Stairs_Metal` 420 (16 x 0.1875 over 4.0, 1.0 wide, 2 stringers, 15 grated treads, rails both sides); `Landing_Metal` 90 (top at 3.0 on 4 posts, pivot ground corner).
- `Railing` 92 (posts at x 0 and 1; next piece brings the post at 2; end a run with `Railing_Corner` 22 = lone post), `Railing_Corner45` 92 (same railing on the diagonal of a 2 x 2 cell, pivot to (2,0,2)), `Balcony` 66 (walkway z 0.15..1.35, top y 0, brackets down to -0.85).
- `Door` 108 (steel 1.2 x 2.2 x 0.05, vision hole, no glass), `Door_In` 88 (wood 1.0 x 2.1): hinge on pivot, leaf +X.

**C tower** (8 m across flats; every tower piece pivots on the octagon CENTRE: place 8 sides at the same point turned k x 45 deg; checked assembled, seams exact): `Tower_Window` 26 (waist 1.0, sill, post at +X corner, head 2.85..3.0, opening between), `Tower_Floor` 28 (no hole), `Tower_Roof` 44 (9.2 across, 0.6 eave, fascia 0.4; light strip = bottom 6 cm band of the fascia, painted light).

**D details**: `Door_Canopy` 180 (3.4 x 1.4, top 2.95; prop rules: pivot ground at middle of back, goes -Z; downlights at (+-0.8, 2.73, -0.75)), `Cornice` 16 + `Cornice_Corner` 56 (bottom of trim at y 0), `Sign_C01` 136, `Banner` 62 (pivot at the hanging bar, hangs to -2.4), `Wall_Light` 82 (light face at (0, -0.10, -0.12)), `AC_Unit` 158, `Antenna_Mast` 750 (6 m lattice + radome to 6.7; limit assumed 900), glass `Glass_1600x1500`, `_3200x1500`, `_Tower` (12 each; pivot = their wall's pivot, same transform; 2 cm in the frame middle).

**Differs / notes**: window 1.6 x 1.5 as asked, not the ART_GUIDE 1.0 x 1.3 window the climb/dive clips were fitted to. Names with `Window` = "has glass" rule in the engine (no `_Broken` variant: glass is separate). Stair collision = engine voxel boxes (not authored). Tower has no door/hatch piece: access needs a decision (floor hatch or door side). Materials flat: plaster, frame, wood, glass, white, red, light, AC grey.

Accepted 18/12/2026 (manager). In game: `assets/base`, assembled by `tools/models/command_layout.py` (map vitrine, group "Comando kit"). Notes for a next round: `Sign_C01` letters read from local +Z (mirrored from the −Z front); tower light strip is paint (engine lights only blocks); no tower door piece (one side left open).
