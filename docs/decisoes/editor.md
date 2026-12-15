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

## Terrain = rules + edits (owner 09/12/2026)
- Height = rules (seed) + edits, same math for drawing and physics (deterministic). Changing an edit rebuilds only touched chunks, no restart.
- **Mixed relief (owner):** rules give the base, owner edits freely. **Brush** (raise, lower, smooth, flatten; v0.9.7) is a main tool. Strokes stored as an **adjust layer** (height-diff grid per chunk, cm, one file per chunk in `game/terrain/`; team: different areas, different files), not a stroke list (thousands would be slow). One stroke = one undo. Med.
- `terrain{ flat_radius }`: flat center, no trees (city).
- **Rules frozen after editing:** the layer stores diffs; changing seed/rule numbers later breaks sculpted areas. Pick rules before the real map (editor warns if they change with saved edits).
- Roads: `estradas.md`. Building base mark: flat footprint, ramps to terrain, moves with the building, trees inside removed.
- Limits: tunnels/caves don't fit a heightfield (special piece if needed); ~1 height point/m: bank edge jagged up close, road and building flat.

## Planned: edit by area, play complete (owner 09/12/2026)
- Editing, world chunks follow the editor camera (only area in use), live world paused.
- Play button: "from here" (character at camera) or "from start".
