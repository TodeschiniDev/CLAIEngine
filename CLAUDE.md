# CLAIEngine — Claude instructions

3D game engine built for Claude to work efficiently (few tokens, headless tests, all text). Owner (Rodrigo) is NOT a programmer; technical decisions delegated to Claude. Owner decisions: single player (multiplayer deferred, door open); 3rd-person open-world action (now: stealth with player bases, `docs/decisoes/visao-bases.md`); tools for him to make content; his own assets.
State (13/12/2026): engine `engine/` (`v0.9.58`, English code); Faroleiros done; playable slice `Fatia1` (sibling repo; open/ask/close it only via `python tools/game_test.py`); phase 2 planning, OPEN items in `docs/COBERTURA.md`; prototypes `prototipos/` (p5 = open world + animated character + editor); libs `third_party/`, big ones via `python tools/download.py`; owner assets `inbox/` (outside git); modeler requests `docs/pedidos/` (`LEIAME.md`).

## Read first
- `docs/DECISOES.md`: decisions + cost to reverse. Don't contradict without telling the owner. Detail in `docs/decisoes/<topic>.md`: only the topic at hand.
- `docs/COBERTURA.md`: everything the architecture must cover; each item decided, deferred (why) or dropped, never "not thought of".
- On demand: `docs/LICENCAS.md`, prototype READMEs.
- Direction docs are for Claude only (owner asks in chat, never reads them): terse English. Convert old Portuguese docs when touched.

## Talking to the owner
- Brazilian Portuguese, simple words, no needless jargon. Dates dd/mm/aaaa.
- He tests by playing: say exactly what to test and what to look for (you can't see his screen).

## Workflow
1. Before code, give an opinion: "Sem ressalvas" (then do it) or "Ressalvas" (problem, recommendation, what changes) and wait.
2. Every delivery: tests pass, `python tools/metrics.py` with no alert, git commit, new decision = one line in `docs/DECISOES.md` + detail in `docs/decisoes/`.
3. Unasked: at the end of each task, point out architecture, organization or cost risks noticed. Record only; no implementation without decision.
4. End of each planning stage: answer "what didn't the owner ask that he should have?".
5. Event-driven cleanup (phase end, metrics warning): `docs/FAXINA.md`.

## Token rules (whole project)
- Small files, one topic each. Modules talk through small interfaces.
- This file stays short: history goes to `docs/DECISOES.md` and git, never here.
- Tool/test output: short on pass ("312 ok"), essentials only on fail.
- Ask the game instead of dumping state; images only when needed, small or cropped.

## Git
- Author: Rodrigo (same as the bussola repo). Commit message via file (`git commit -F`).
- GitHub: TodeschiniDev/CLAIEngine (public, no license: no secrets or personal data). CI tests Windows, Linux and determinism on each push. Push without waiting; read the last run before the next push; tag only after success.
- Commands for the owner: Command Prompt (cmd), tested first.
