# REQ-10: Command detail kit + surface textures (visual target)

What for: the vitrine map (`ProjetoFOB/game/maps/vitrine/`) is the Command building made of plain blocks; the reference pictures (`docs/decisoes/alvo-visual.md`, owner's Command images) show frames, trims, canopy, railing, sign, banners, lamps, real concrete and wet asphalt. Light is done; without these pieces the comparison stops. Read `docs/ART_GUIDE.md` first.

## Rules
- Folder `base/`, names `SM_Base_...`, front −Z, pivot bottom center (wall-mounted ones: center of the back, like REQ-09 signs).
- Realistic, prototype quality (fast, swappable). Real meters. Full map sets (color, `_N`, `_R`).
- No downloads, no paid generation: model and texture in Blender (procedural, baked). Reuse `T_Base_Concrete`, `T_Base_Metal`, `T_Base_Steel` where they fit.
- No words except the code "C-01" (game will have several languages).
- Collision: up to 16 boxes; decorative pieces may be thin (they sit on walls).

## Items
1. `SM_Base_Window_Frame_W12`, `_W16`, `_W20`, `_W24`: dark metal frame for a wall opening 1.2 / 1.6 / 2.0 / 2.4 m wide × 1.5 m tall, 0.15 deep, one vertical mullion (two on 2.4), sill lip 4 cm out. No glass (the engine draws it). ≤ 200 tris each.
2. `SM_Base_Window_Frame_Small`: same for 1.2 × 0.8 m. ≤ 150.
3. `SM_Base_Cornice`: roof edge trim, 2.0 m long, 0.30 tall, 0.25 out; ends meet the next one; `SM_Base_Cornice_Corner` (90°) and `_Corner45` (for the octagonal tower). ≤ 120 each.
4. `SM_Base_Door_Canopy`: concrete canopy over the entrance, 3.4 × 1.4 m, 0.25 thick, two thin steel posts to the ground (2.9 m clear), two round downlights underneath (unlit; the engine lights them). ≤ 400.
5. `SM_Base_Railing`: balcony railing segment 2.0 m, 1.1 tall, steel posts + 3 rails; `SM_Base_Railing_Corner45`. ≤ 200.
6. `SM_Base_Sign_C01`: wall plate 1.2 × 0.5 m, 3 cm, white letters "C-01" on dark gray. ≤ 60.
7. `SM_Base_Banner`: vertical red banner 0.8 × 2.4 m, white diamond emblem, on a thin top bar. ≤ 40.
8. `SM_Base_Wall_Light`: small wall lamp (bracket + box, light faces down/out), 0.35 wide. Unlit. ≤ 100.
9. `SM_Base_AC_Unit`: rooftop AC box 1.0 × 0.8 × 0.6 m with fan grille on top. ≤ 250.

## Surface textures (tileable, 4 m per tile, 2048, color + `_N` + `_R`)
10. `T_Base_Concrete_Wall`: cast concrete panels (form-tie holes, panel joints every 2 m, light stains).
11. `T_Ground_Asphalt`: worn dark asphalt (fine aggregate, a few cracks). `_R` low where it would hold water.
12. `T_Ground_Concrete_Slab`: yard slabs 2 × 2 m with joints.
(Engine side, manager: blocks will use 10 and the ground 11–12; not your work.)

Done when: all files in `inbox/REQ-10/` (sources/scripts in `fonte/`), vitrine run on each, `## Result` appended here.
