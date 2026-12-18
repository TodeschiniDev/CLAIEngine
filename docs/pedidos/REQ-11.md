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
