# Manager and collaborators (owner, 17/12/2026)

Owner talks only to the manager (main session). Manager plans, splits, starts collaborators itself (standing yes), reviews, merges, delivers. Owner doesn't know how to split: the manager decides.

- Collaborators = subagents (Agent tool, background), not app sessions (those wait for his click). Their tool output stays out of the manager's context: keeps the main chat short.
- Kinds:
  - reader: research, review, find code. No worktree; cheaper model (sonnet/haiku).
  - maker: writes code. `isolation: "worktree"`; first `python C:/Rodrigo/ClaudeProjects/CLAIEngine/tools/worker.py setup` (configures engine/build with the main `.downloads`, no links), then builds in its `engine/` (first build ~3.5 min, 221+ engine tests). Commits to its branch. Never: push, pin, tag, ProjetoFOB, owner folders, `docs/DECISOES.md`, `next_steps.txt`, the twin game.
  - modeler (owner, 17/12/2026: no longer a chat he opens): the manager writes `docs/pedidos/REQ-NN.md` (spec only; `pedidos/LEIAME.md`), starts a subagent "act as the modeler: read docs/ART_GUIDE.md and docs/pedidos/LEIAME.md, do REQ-NN", then checks the delivery and accepts or restarts it with a redo note. Owns only `docs/pedidos/` and `inbox/REQ-NN/`. Uses his live Blender (Blender MCP): only one modeler at a time, and Blender must be open (if not, ask him to open it). Downloads (even CC0): one yes from the owner per request, listing files and sources, asked by the manager before starting. Paid generation (generate_3d etc.): always his yes. Never: engine code, ProjetoFOB.
- Split by area, never one file in two briefs. Engine areas: core (simulation, physics, Lua bindings: one maker at a time), editor, graphics, audio, app, tools. Game (ProjetoFOB, owner's live folder, no worktree): one writer at a time, the manager unless a brief gives it.
- Game window: port 7788 and the twin are single: only the manager opens the game. Makers prove with headless tests; game tests run at the manager's delivery after merge.
- Brief: goal in one sentence; files/area allowed; done = which test proves it; out of bounds; report in <=10 lines (changes, branch, test counts, doubts).
- After reports: manager reads each diff, merges (`git merge --no-ff <branch>`), one delivery for the batch (tests by area, maps, pin, commit, push).
- Worth it only for >=2 independent pieces of >~15 min each; otherwise the manager alone (setup + brief cost more).
