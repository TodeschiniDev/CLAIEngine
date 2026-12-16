# Editor (owner's and Claude's tools)

Decided with owner 08/12/2026 ("Sim, como recomendou").

## Owner decisions
- **Inside the game window:** Tab toggles edit mode; you see the game itself. Dev PC only (mouse + keyboard); shipped game has no editor. Low.
- **Separate file:** editor writes `game/placed.lua` (generated, readable, one line per object), loaded after `level.lua` (hand-written rules). Low.
- First piece: place, move, turn, delete; panel with the selected object's numbers; undo and save. Rest later. Low.

## Technical
- **Everything is a text command** (`place`, `move`, `turn`, `delete`, `adjust`): panel, mouse and Claude's conversation send the same ones. Each stores its inverse: unlimited undo/redo. Med.
- `place { archetype, x, y, z, yaw, size }`: static object. `adjust { archetype, field = value }`: presentation-only archetype numbers (e.g. rifle grip), live. Object changes apply to the running world without restart (v0.9.3, `apply_placements`); only undoing an archetype adjust reloads the level.
- Code `src/editor/`: `edits.cpp` (commands, undo, writes `placed.lua`), `editor.cpp` (fly camera, mouse ray pick, drag, click places, Ctrl+D), `editor_ui.cpp` (panel), `editor_panel.cpp` (ImGui via a `FrameLayer` of Video). Conversation: `edit on|off`, `edit <command>`. `GameConfig.editor = false` when shipped.
- Panels: Dear ImGui 1.93.0 (MIT) via `tools/download.py`; only editor files see it (metrics rule).
- UI style: `editor-interface.md`; owner tweaks: `ajustes-no-editor.md`.

## Buildings and several pieces (`v0.9.74`, 15/12/2026, owner: "mover um prédio inteiro")
- `Placement::group` (`place{ group = "Dormitório" }`) = building. Commands take a set (names with commas, or `@Name_With_Underscores`): `shift`, `spin`, `copy_set`, `delete_set`, `group`, `ungroup`, `level_set`. `edits_groups.cpp`, one undo each. Med.
- Mouse (`group_tool.cpp`): click = whole building; double click = inside it, one piece at a time until a click outside; Shift+click in/out. Rectangle (`v0.9.75`): drag from where there is no piece (replaces), Shift+drag from anywhere (adds). Ctrl+A = all; `*` = all in commands. Thin box per building/loose piece (up to 80). Drag keeps the height over the ground at its middle; steps of 0.5 m with the grid. What is dragged is drawn where it will land (`DrawItem::object`), single pieces too.
- Patrol points over floors/roofs of every whole building in the set (all points when everything moves; roads and ground stay) (`slab`: both halves >= 0.9, half height <= 0.5) go along. A loose piece placed or dragged over a slab joins the building; leaving is by hand ("Tirar esta peça").
- `level_set`: ground flat at the floor's top - 6 cm, 1.5 m around, then back to what it was over 1.5 × the difference (2 to 12 m) (`level_ground`). Computed without the roads (until v0.9.81 the editor kept the roads of when it opened and counted them twice: craters and ridges). The ground becomes firm (second grid in the `.ter`, 0-100): road banks leave it alone from 3 m off the road; the smooth brush lets go.
- `M` (owner, 16/12/2026, `v0.9.83`): the chosen piece or building goes to where the mouse points (`bring`): a piece lands as a dragged one; several keep their height over the ground. Conversation: `edit point x y bring`.
- Pale straight lines on hills = chunk edges whose normals saw one side only (`chunk_mesh_from`, fixed `v0.9.83`: the neighbor's ground counts; a sculpted tile also remakes the chunks after it). Measured meanwhile, not visible, left alone: the rules' value noise has zero slope across lines each 220 m. By button, never by itself. The old flat place stays flat.
- Not done: buildings saved as a reusable piece for other maps (comes with ready-made buildings with levels).

## Terrain = rules + edits (owner 09/12/2026)
- Height = rules (seed) + edits, same math for drawing and physics (deterministic). Changing an edit rebuilds only touched chunks, no restart.
- **Mixed relief (owner):** rules give the base, owner edits freely. **Brush** (raise, lower, smooth, flatten; v0.9.7) is a main tool. Strokes stored as an **adjust layer** (height-diff grid per chunk, cm, one file per chunk in `game/terrain/`; team: different areas, different files), not a stroke list (thousands would be slow). One stroke = one undo. Med.
- **Height lines (`v0.9.76`, owner: hard to judge hills):** L or bar button; every 1 m, colored every 5 m, thick every 25 m, by height over the sea: 0 blue, 25 green, 50 yellow, 75 orange, 100 red, 150 purple (owner 16/12/2026; `height_color` in `scene.frag`, legend `heights_legend`: change both) (at half meters: flat places at whole ones had dirty edges), over ground and roads. In `scene.frag` (`DrawItem::contours`, glow -1), no mesh work; hidden on flat ground and where lines would touch. Offered, not done: height readout at the mouse from a marked point; 1.80 m figure by the brush.
- `terrain{ flat_radius }`: flat center, no trees (city).
- **Rules frozen after editing:** the layer stores diffs; changing seed/rule numbers later breaks sculpted areas. Pick rules before the real map (editor warns if they change with saved edits).
- Roads: `estradas.md`. Building base mark: flat footprint, ramps to terrain, moves with the building, trees inside removed.
- Limits: tunnels/caves don't fit a heightfield (special piece if needed); ~1 height point/m: bank edge jagged up close, road and building flat.

## Planned: edit by area, play complete (owner 09/12/2026)
- Editing, world chunks follow the editor camera (only area in use), live world paused.
- Play button: "from here" (character at camera) or "from start".
