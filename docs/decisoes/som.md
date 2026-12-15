# Sound: recorded files, walls (v0.9.67, 14/12/2026)

- `sound{ file = "sounds/x.wav" | "sounds/folder", vary, volume, reach, loop, parts }`. Folder = takes; never the same twice in a row; `vary` = pitch ± per play. Paths from the game's assets folder.
- Missing files: the made-up `parts` stand in; the window notes what is missing. A part may be a file (`at`, `volume`): mixed into the made-up sound (reload).
- Decoding: miniaudio (wav, mp3, flac) → mono 48 kHz, once per file, kept across matches (`audio.cpp` only; `takes.cpp` builds the takes). No ogg.
- Which take and pitch: the audio's own little random (presentation; never the sim's).
- Walls: `walls_between` (still bodies, up to 3, ends 0.25 m ignored, thick wall may count twice). Listener = camera eye. Each wall: ×0.35 loudness, dull 0.8 / 0.92.
- `game.walls(a, b)` for the game: ProjetoFOB soldiers hear the player's noise × 0.5^walls.
- `game.ground(o)`: "road", "terrain", a piece's archetype, "" in air. ProjetoFOB steps: dirt on terrain, concrete on road/pieces; walk/run.
- Bought sounds (Unity Asset Store): only in ProjetoFOB `assets/sounds` (outside git), list in `ORIGEM.txt` there. Never in this public repo.
- Not done: guns still made-up (packs have pistols/shotgun only); interiors sound as dirt (no floor pieces); night ambience plays at any hour; no music; no echo of rooms.
