# Roads (editor)

Decided with owner 09/12/2026: Bézier, auto handles he can drag; lane first, sidewalk later. Done v0.9.8. Junctions/roundabouts/network: `estradas-encontros.md`.

- **Mark:** points, handles (only once dragged), width, type (`street`, `highway`, `dirt`). One file per road `game/roads/road_NNN.road` (text; team-friendly). Moving a point rebuilds the road.
- **Curve:** Bézier between neighbors; auto handle = 1/6 of neighbor span (Catmull-Rom-like). Center line stored every meter.
- **Ground:** flat across (lane + 1 m shoulder) at road height; along, terrain smoothed (8 m each side), max 8% slope; bank to natural ground (1.5 × difference, ≤ 12 m). Layer after the brush: moving the road doesn't ruin sculpting; sculpting under it rebuilds the road. No trees/rocks on the lane.
- **Order:** roads built by name order; each settles on ground as earlier ones left it.
- **Drawing:** strip 5 cm above ground **as the terrain has it** (5 lines across): ground never pokes through. Physics = the terrain itself, at lane height.
- **Who owns the ground (v0.9.15):** inside a junction, it; on a road's flat part, that road (nearest); another road's bank never lifts asphalt. Elsewhere banks blend.
- **Editor:** "Roads" panel. Click adds a point at the selected road's end (or starts one); drag moves point/handle; Delete or right click (no drag) removes point; Shift+Delete / Shift+right click deletes the road (v0.9.18–19); grid applies.
- **Handles (v0.9.12, owner):** points (orange squares) and selected handle (pink line) drawn on top; picked by screen pixels (12 px), highlight before click; click almost on top (≤ 26 px) does nothing (no accidental points). Blue preview while dragging, faint before next point; nothing over panels. Conversation: `edit tool road|pick`. Commands `road_new/add/move/handle/erase/delete/set`, undoable.
- **Insert, release (v0.9.16):** click on the selected road inserts between neighbors (`road_insert <road> <before> x z`); Esc releases (next click starts another).
- **Close/extend (v0.9.15):** with the first point selected, click adds before it (`road_add <road> x z start`); "Close road" (`road_close <road> on|off`, `closed` line; ≥ 3 points; smooth seam).
- **Snap (v0.9.17, Cities: Skylines idea):** new/dragged point snaps, in order: to a road point (blue ring); to another road's middle (blue cross, exact T); to round angles from previous point (15°, catches at 3°; whole-meter lengths; dashed guide); else grid. Alt = no snap. Near mouse: length, curve, slope %.
- **Order (10/12/2026, owner delegated):** snap → roundabout (done) → sidewalk/curb (before buildings: lot start) → block grid with buildings → painted lines and texture in the visual finish. Later: sharp corners, change type of a stretch, parallel roads, bridges/tunnels as "raised roads".
- **Sidewalk and curb (v0.9.20):** 15 cm above lane both sides (street 2 m; highway/dirt none; per road `road_sidewalk <road> <0–2.5>`, `sidewalk` line, panel slider; ≤ 2.5 m as junction corners are r 3). Stops at junctions and follows their corners. Flat ground to lane + sidewalk + shoulder; no trees. **Physics:** static mesh per terrain chunk (born/dies with it, rebuilt when roads change), curb as a **60 cm ramp** (a straight step made the character hop); drawing keeps it square. Physics sees only triangle fronts: each faced up/out when made (v0.9.21; one side of the street didn't hold), tested. `road_walk.h`.
- **Textures (v0.9.25):** REQ-01 (`pedidos-de-modelos.md`). Later: painted lines.
