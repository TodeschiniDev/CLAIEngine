# CLAIEngine — Claude instructions

3D game engine built for Claude to work efficiently (few tokens, headless tests, all text). Owner (Rodrigo) is NOT a programmer; technical decisions delegated to Claude. Owner decisions: single player (multiplayer deferred, door open); stealth, invading player bases (`docs/decisoes/visao-bases.md`); tools for him to make content; his own assets.
State: engine `engine/` (version: latest git tag); the game = `ProjetoFOB` (sibling repo, was Fatia1; open/ask/close it only via `python tools/game_test.py`); plan `docs/decisoes/plano-bases.md` + terrain track `docs/decisoes/geracao-de-terreno.md` (current), OPEN items in `docs/COBERTURA.md`; prototypes `prototipos/`; libs `third_party/`, big ones via `python tools/download.py`; owner assets `inbox/` (outside git; `python tools/backup.py` when they change); modeler requests `docs/pedidos/` (`LEIAME.md`).

## Read first
- `docs/DECISOES.md`: decisions + cost to reverse. Don't contradict without telling the owner. Detail in `docs/decisoes/<topic>.md`: only the topic at hand.
- `docs/COBERTURA.md`: everything the architecture must cover; each item decided, deferred (why) or dropped, never "not thought of".
- On demand: `docs/LICENCAS.md`, prototype READMEs. Direction docs: terse English, Claude only.

## Talking to the owner
- Portuguese, simple words, dates dd/mm/aaaa. He tests by playing: say exactly what to test and look for.

## Workflow
1. Small and clear: just do it. Big, costly or hard to reverse: "Ressalvas" first (problem, recommendation, pequeno/medio/grande), wait. Report: "feito"; explain only design/art/gameplay deviations.
1b. One conversation per big topic. Parallel work: I manage, collaborators are subagents (`docs/decisoes/colaboradores.md`).
1c. Time per activity (owner): `tools/tempo.py` (inicio at task start, builds via rodar, fim summary in the report).
2. Every delivery: tests pass (game: areas the change can break, all on the day's first run; `tools/test_plan.py`, `ProjetoFOB/tests/areas.txt`), `python tools/game_test.py maps`, `python tools/metrics.py` no alert, commit. Paperwork only for owner or costly decisions (`DECISOES.md` line + `docs/decisoes/`); detail in code comments and commits. Owner's list `ProjetoFOB/game/planning/next_steps.txt` when he has something to test or decide (`notes.txt`: read only). End of turn: `python tools/listen.py` in background; answer him with `--reply`.
2b. Any model or texture with a reference image: skill `modelar-por-referencia` (measure, build, compare, his yes, then game).
3. Unasked: point out real architecture/cost risks only; record, no implementation without decision.
4. End of each planning stage: answer "what didn't the owner ask that he should have?".
5. Event-driven cleanup (phase end, metrics warning): `docs/FAXINA.md`.

## Token rules (whole project)
- Small files, one topic each, small interfaces. This file short: history in `DECISOES.md` and git.
- Tool/test output short on pass; ask the game instead of dumping state; images small or cropped.

## Git
- Author: Rodrigo (same as the bussola repo). Commit message via file (`git commit -F`).
- GitHub TodeschiniDev/CLAIEngine, public: no secrets or personal data. CI Win, Linux, determinism; push without waiting, read last run before next push, tag only green.
- Commands for the owner: Command Prompt (cmd), tested first.
