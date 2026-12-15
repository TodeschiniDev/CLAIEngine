# Roads: junctions, roundabouts, road network

Split from `estradas.md`. Junctions have no file: derived from roads.

- **Junctions (v0.9.14):** found automatically: two roads crossing (X) or a road end whose lanes touch another (half widths + 1 m; end moved to junction center) (T); close junctions merge. One height (smoothed natural ground); roads arrive within 8%. Own asphalt with rounded corners (r 3 m), 4 cm above lanes (lanes continue under: no gaps on curves); flat ground to outline + shoulder, then bank. Widest road's color.
- **Heights (v0.9.16):** each junction at the mean of its roads' heights there; junctions on the same road pulled together until the road fits 8% between them. Else X+T on a hill made a step.
- **Network** (`road_graph.h`): nodes = junctions and loose ends; edges = road pieces with length; Dijkstra. Owner: base for map, minimap, GPS, traffic, AI.
- **Roundabout (v0.9.18, as in Cities: Skylines 2):** panel size (12/16/22 m lane-center radius, or free 6–50 m) + "put on a junction"; nearest junction to mouse (60 px) previews; click = `road_roundabout x z r` (one undo). Made of **plain roads**: closed 8-point ring (auto handles: < 1% off circle), widest local road's type and width; roads entering are cut at the ring's center line (pieces = new roads; cut closed road becomes open); ends touch the ring and become T. Editable like any road. Pure `make_roundabout` (`road_roundabout.h`).
- **Ring radius (v0.9.19):** `road_ring <ring> <r>` grows/shrinks around center; ends touching it (≤ 0.6 m) follow straight. Ring = closed road with all points equidistant (2%).
- **Outline on curved roads (v0.9.19):** each arm's cap at the road point `reach` away, square to the road there; between two sides of the same road the outline follows its edge sample by sample. Test: no junction asphalt inside the roundabout island.
- **Junction sidewalks (v0.9.20):** outline stores curb lines between arm pairs (`curbs`); sidewalk goes outward from them at junction height. Junctions flat to radius + sidewalk + shoulder. Arm ends use road direction from both sides (one side opened a wedge gap on rings, v0.9.22; test walks the sidewalk for holes).
- Risks: arms arriving at near-equal angles give merged junctions; auto arm curve arrives in the previous point's direction, not always straight. If it bothers: fine junction tuning ("later").
