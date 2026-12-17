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

Terrain (brush, trees, steep ground, height lines): `terreno.md`.

## Planned: edit by area, play complete (owner 09/12/2026)
- Editing, world chunks follow the editor camera (only area in use), live world paused.
- Play button: "from here" (character at camera) or "from start".

## Paint (owner 16/12/2026, `v0.9.85`)
- Why: inside color = outside color, hard to orient on entering; later the player customizes. Colors only, no textures.
- `Placement::paint`: a color per side of a block (+x -x +y -y +z -z), `paint = "c04030 - ..."` in placed.lua; drawn as an 8 mm sheet (`graphics/paint.cpp`), no shader; body kept (picture only). Models keep their own colors.
- **Level the ground under one piece too (`v0.9.91`, owner: guard post and towers):** the "=" button also in a single piece's panel; `building/Torre` (tower + footing) in the Prédios list.
- **To do (owner, 16/12/2026): a tool that plants trees where he wants, spread naturally** (brush with density, mix of models, random turn and size, off roads and buildings; props, not the terrain's own trees).
- Tool 6: one side of the wall (blocks of the building in one plane that touch, slabs aside), only the block, or the whole inside (`inside_of`: wall sides with floor below and roof above). Commands `paint`, `paint_inside`.
- Known: a wall shared by two rooms along one block face = one color for both; "only this block" splits it where blocks end.
- Window with panels as a picture: `tools/window_photo.py <pid> <out.png>` (`photo` has only the game).
- **Pieces meet (`v0.9.96`, owner 17/12/2026, both asked):** `snap_tool.cpp`. Stick: placed (ghost), dragged or M-brought single piece moves to touch (face to face) or line up (flush, when next to it) any piece within 15 m turned like it (0/90/180/270 off), if within 0.3 m per axis; uses the model box (`extent`, middle from pivot), else the collision box; vertical not (land() does tops). Alt = loose. Settle: B or End (conversation `edit settle`): highest thing under the inset footprint (3x3 rays) or lowest ground (never floats, as the grid), one piece = move; several = one shift, the piece with least room touches, a floor under other pieces of the set sunk on purpose ignored. Low.
- **Place and turn (`v0.9.97`, owner note):** Colocar: press = piece stays (`holding`, `hold_at`), turns toward the mouse past 0.6 m (15 deg, 5 without grid); release = put. Esc while held = not put.

