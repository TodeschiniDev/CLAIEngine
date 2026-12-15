# Maps: one game, several places (v0.9.72, 15/12/2026)

Why: the valley came in and the old area stays for trying mechanics and for the tests. First step of "a list of bases to invade" (`plano-bases.md`): a `.base` file will fill the same role.

- `game/`: rules, `level.lua` (what all maps share), tuning, collision. `game/maps/<name>/`: `map.lua`, `placed.lua`, `terrain/`, `roads/`, `patrols/`, `player_start.txt`. A game without `maps/` works as before (map "").
- `GameConfig.map` = the one that opens; `--map NAME`; `game_test.py up --map valley`. `new_match(folder, error, map)`, `load`, `verify` the same. `simulation/loading.cpp`.
- `use("name")` looks in the map's folder first: `level.lua` and rules read `use("map")` (numbers and texts only).
- The editor writes in the folder of the open map. No way to change map inside the game yet (comes with the "Invadir base" menu).
- **Saved versions (`v0.9.74`, owner: "salvar para poder voltar atrás")**: `game/maps/<map>/versions/<id>/` = full copy of its files + `version.txt` (name, date). `editor/versions.cpp`: `version_save <name>`, `version_load <id>`, `version_delete <id>`, `version_list`; disk icon on the bar. Load = one undoable command, and the map of before goes to the version `antes-de-voltar` (one, overwritten). Tuning and `player_start.txt` not in it. In the game's git. Low.
- **Lab (owner, 15/12/2026: "um mapa para fazer os seus testes"):** `game/maps/lab`, whole map from `ProjetoFOB/tools/make_lab.py` (ramps of 10/20/30/60%, 12 m hill with a dirt road, two houses, one of each obstacle, walled yard with two soldiers, crossing). Change it at will; run the script for a new one (its version `original` too: the owner goes back by the disk icon). `game_test.py up` opens it; `down` puts the lab and `tuning.lua` back (`--keep`: not). The owner opens it by `area_de_teste.bat`. `test_area` stays for the automatic tests only. The valley only to see something of his own map.
- A version opens as a map: `--map valley/versions/original`. `test_valley.cpp` plays `original` (winnable by each way in); the live map is only checked to open, with card and soldiers: the owner edits freely. **Never delete or overwrite `original`.**
- `archetype { color }`: color of the block that stands in for a model.
- A replay says "a fase mudou" when played on another map (the recording does not name its map yet).
