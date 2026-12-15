# English names in code

Owner 07/12/2026 (industry standard; a hired team, e.g. for console ports, must read the code). Done in engine v0.6 and Faroleiros.

- English: code folders/files (`engine/src/simulation|graphics|audio|app`, `engine/tests`, `tools/`, `third_party/`, `.downloads/`; game `game/`, `tests/`, `src/main.cpp`, submodule `claiengine/`); C++ types/functions/variables; Lua level vocabulary and `game.*`; game files `level.lua`, `behaviors.lua`, `tuning.lua`; conversation commands, replay format, test modes; object/behavior/value/sound/knob names.
- Portuguese: talk with owner, commit messages, game texts (`strings{}` pt + en), knob descriptions the owner reads, owner scripts (`compilar.bat`, `jogar.bat`, `ajustar.bat`), owner/modeler docs (`docs/pedidos/`, `inbox/LEIAME.md`).
- Direction docs: terse English (owner never reads them, 11/12/2026).
- Old code comments, error messages, Python internals: English when the file is touched (cleanups check). Player-facing error messages stay Portuguese.
- Prototypes: frozen proofs; only renamed folder paths changed.
- Physics fingerprints changed (object names enter them); math and photos identical.
