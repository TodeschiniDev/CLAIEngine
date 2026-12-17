# Tools: build, GitHub, metrics, prototypes

Decided 11/11/2026.

- Build: CMake + MSVC (VS 18 Build Tools on owner's PC); gcc on Linux. Short-output scripts `build.bat` (cmd, owner) and `build.sh`. Low.
- Libraries copied in `third_party/` (version in folder name), recorded in `docs/LICENCAS.md`. Low.
- GitHub TodeschiniDev/CLAIEngine, **public** (free CI; no secrets or personal data). Each push builds and tests on Windows and Linux and compares fingerprints. Push, never wait; read last run before next push; tag green commits in the next delivery. Low.
- Line endings fixed (`.gitattributes`: LF, except `.bat`). `.gitignore` without loose patterns like `build/` (on Windows they match libraries' `Build/`). Low.
- Metrics `tools/metrics.py` each push and delivery: startup docs, file sizes, module links, test time, cost per step, photo size. Alert fails; warning informs; times only warn. Low.
- Limits rule: a metric limit rises only with a line here saying why (else raising is the easy way out).
- Prototypes (owner): never deleted; executable record of each proof, still tested each push; may duplicate code among themselves (frozen). Engine may not. Low.
- Cleanup by event (`docs/FAXINA.md`): phase end, > 60 commits since last (metrics warn), doc warning; tag `faxina-N` resets count. Low.
- `download.py` deletes AI instruction files shipped in third-party projects (CLAUDE.md, AGENTS.md; SDL has two): their rules, would cost tokens and mix instructions.
- Engine in `engine/` (library `claie`: `simulation/`, `graphics/`, `app/`); tagged versions; games use it as a submodule pinned to a version. Med.
- Level files: line endings normalized before fingerprinting (Notepad edits don't break replays). Low.
- Engine passes C++20 and `-ffp-contract=off` to the game.

## Backup (15/12/2026, owner: OneDrive)
- `python tools/backup.py`: game `assets/`, `game/` and `inbox/` -> `OneDrive/Backup_ProjetoFOB/atual/`; what was changed or deleted goes to `antigos/<date>/`, so a deletion never reaches the only copy. Each copied file compared. By hand for now: run when art changes. Project folder never inside OneDrive (locks files while compiling). Nothing deletes `antigos/`: look at its size sometimes.
- Studio library (`CasaDoPaoDeQueijoAssets/dados/`) is out of its git too and not in this backup.

## Faster CI (12/11/2026, owner)
- Was ~11 min rebuilding everything (Jolt, SDL, Lua, Recast, five projects).
- `build/` and `.downloads/` cached (`actions/cache`). Checkout stamps "now"; `tools/cache_dates.py` sets an old fixed date on all files and now only on those changed since the cached build, so only those rebuild. Also inside the game's engine submodule (18/11/2026; tested by `tools/test_cache_dates.py`).
- Full rebuild if: no cache, unknown cached commit, new download (versions in key) or new compiler (in key). Commit mark written only after tests pass.
- Tag pushes don't run CI (tag points to a checked commit).
- Game-only (Lua) changes may go to owner before CI; engine changes need Win×Linux proof before tagging.
- Accepted risk: incremental build can hide a from-scratch error (deleted file still used). Remedy: GitHub "Run workflow" with `COMPILAR_DO_ZERO`, once per phase (not weekly: project may sit idle for weeks).
- Warnings kept on purpose (Faxina 11, 17/12/2026): `visao-bases.md` 6.3 KB (owner's whole vision, one topic, read rarely; split if it passes 8); `app.cpp` 7 modules (the window loop ties them; split when it grows, as Faxina 10 noted).
