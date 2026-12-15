# Keycard mission (slice step C, 14/12/2026, `v0.9.59`)

- Win = take the card and leave by the edge alive (owner, 10/12/2026). `game/mission.lua` (ProjetoFOB).
- Card = first `city/SM_Item_Keycard` the editor placed; moved or removed there, the mission follows (none = no mission). F within 1.8 m, nothing between. Taken = destroyed.
- Area = circle of MISSION_AREA (45 m) around the card's place. Why: no exit piece to place, works in any map or player base; start (-40, 2) is just outside. Edge drawn on the ground only with the card in hand.
- Leaving while chased counts. No extra alarm when the card goes.
- End screen: time, soldiers down, times on alert (2 s without any alert soldier = new one). Base for a grade later.
- Engine: `game.first(archetype)`, `game.finish(key, "key value" lines)`, `gizmo{}` without switch (always) and with own center `x`, `z`, text panels translated and shadowed.

## Open
- Death = mission lost (owner 14/12/2026: no saved points for now; tests need it).
- Prompt says only the keyboard key, not the pad's.
- Several missions or objectives: one file for this one; generalize when the second comes.
