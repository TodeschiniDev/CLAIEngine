# Maps: one game, several places (v0.9.72, 15/12/2026)

Why: the valley came in and the old area stays for trying mechanics and for the tests. First step of "a list of bases to invade" (`plano-bases.md`): a `.base` file will fill the same role.

- `game/`: rules, `level.lua` (what all maps share), tuning, collision. `game/maps/<name>/`: `map.lua`, `placed.lua`, `terrain/`, `roads/`, `patrols/`, `player_start.txt`. A game without `maps/` works as before (map "").
- `GameConfig.map` = the one that opens; `--map NAME`; `game_test.py up --map test_area`. `new_match(folder, error, map)`, `load`, `verify` the same. `simulation/loading.cpp`.
- `use("name")` looks in the map's folder first: `level.lua` and rules read `use("map")` (numbers and texts only).
- The editor writes in the folder of the open map. No way to change map inside the game yet (comes with the "Invadir base" menu).
- **Saved versions (`v0.9.74`, owner: "salvar para poder voltar atrás")**: `game/maps/<map>/versions/<id>/` = full copy of its files + `version.txt` (name, date). `editor/versions.cpp`: `version_save <name>`, `version_load <id>`, `version_delete <id>`, `version_list`; disk icon on the bar. Load = one undoable command, and the map of before goes to the version `antes-de-voltar` (one, overwritten). Tuning and `player_start.txt` not in it. In the game's git. Low.
- A version opens as a map: `--map valley/versions/original`. `test_valley.cpp` plays `original` (winnable by each way in); the live map is only checked to open, with card and soldiers: the owner edits freely. **Never delete or overwrite `original`.**
- `archetype { color }`: color of the block that stands in for a model.
- A replay says "a fase mudou" when played on another map (the recording does not name its map yet).
