# Claude's eyes: held camera, photo strips, limbs (owner idea, 11/12/2026, `v0.9.44`)

Owner: "create tools so you can see better". Pictures alone failed (follow camera inside walls).
- `look <name> [front|back|side|side2|top|deg][:dist:height] [dist] [height]`: camera held on a character, side fixed in world when chosen (from its facing); `look off` returns the rig. `app/look.cpp`.
- `frames <name> <every steps> <n<=12> <file> [sides...]`: steps the match, one 320x240 shot per side per moment, one PNG grid in `screenshots/` (row = moment, column = side). Draws every step (puppet clock clamps at 0.1 s).
- `limbs <name>`: world positions of hips, hands, feet, head as last drawn. Best tool: numbers beat pictures for contact (feet vs wall face, sill height).
- `edit go <x> <z> <dist>` (editor open), `edit look 88`, `photo`: any place of the map from above.
- Found with `limbs`: in-place clips kept the hips' frame-0 x/z offset (run-up clip drawn 1.43 m off the body; dive 1.76 m ahead). Fixed: hips pinned over the rest spot (`retarget.cpp`, root in `character_asset.cpp`); visual hips = body now.
- `camera` (view, distance, where the followed hips fall on screen 0..1, FORA = off), `camera giro <deg>` (turn the player's camera). Smoothing runs on real time: measure camera unpaused, sampling every 0.1 s (scratch `sample.py`); paused `step N` gives no time to smooth.
- Game side (ProjetoFOB): crossing refusals write the reason in `status` ("Não atravessou: ...", with what blocks) — read by `where player` and the Ctrl+click window.
- Workflow: back up `game/`, freeze soldiers (`switch FREEZE`), temp pieces via `edit place`, measure with `limbs` every 3-4 steps, restore `placed.lua`. Editing behaviors.lua restarts the match (glass whole again).
- Cost to reverse: low.
