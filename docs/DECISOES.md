# CLAIEngine decisions (summary)

One line per decision + cost to reverse (Low/Med/High). Detail: `docs/decisoes/<topic>.md`, only the topic at hand.

## Foundation — `fundacao.md`
- Engine for Claude to make games in text; 3rd-person action, owner's assets; generic core + game layer; one repo per game. Med.
- C++ core; Lua 5.4 locked for logic, no own language. High.
- PC/Steam (Win, Linux, Steam Deck = reference; Proton plan B); no consoles. Med.
- Single player; multiplayer deferred (09/12/2026); sim separate from picture, copyable state. High.
- Game ProjetoFOB (15/12/2026): invading player bases from a data file, no network at first; lots not open world; modular defenses + ready-made buildings that level up and make resources; robbed up to a cap; studies in parts; two factions, seasons, cosmetics; Steam before any server (`visao-bases.md`, `predios-da-base.md`, `plano-bases.md`). Med.
- Full determinism kept without multiplayer (bots, repro, rewind); data in C++, stateless Lua. High.
- SDL3, Jolt; permissive licenses only. High.
- Maps: rules in `game/`, each place `game/maps/<name>/`; `--map` (`mapas.md`). Low.
- Saves and levels versioned + migrated; each game pins engine version. High.
- Deferred: engine license; official mods.

## Lua, determinism — `lua.md`, `determinismo.md`
- Lua compiled as C++, fixed hash seed, no os/io/require/load/coroutines, locked globals; object = number, `game.*`. Med.
- Object values (`game.value`/`game.set`) are state; Lua memory lives there. Med.
- Own math in C++ and Lua; no FP contraction. Med.
- Jolt 5.6.0 deterministic, only `physics.cpp` sees it; snapshot = state + Jolt state; create/destroy at step end. High.

## Conversation, replay, tests — `conversa-e-replay.md`, `ferramentas-de-teste.md`, `testes-do-dono.md`
- Local TCP, one line per question; world fingerprint; in-memory logs. Low.
- Claude tests only via `tools/game_test.py` (port 7788, twin folder `ProjetoFOB-teste`; owner keeps working). Low.
- Input queue; match always recorded; text replay points to divergence. High.
- Claude's eyes: `look`, `frames`, `limbs` (`olhos-do-claude.md`). Low.
- `test_switch{}` (F5-F8, queued = replayable), `gizmo{}`, time bar (last 5 s, scrub, redo). Low.
- Owner records tests, Claude keeps them as game tests; game tests run by area. Med.

## Picture, viewer — `imagem.md`, `visualizador.md`, `camera.md`
- SDL3 GPU, Vulkan only; glTF/FBX; GLSL→SPIR-V; live reload. Low.
- Test photos via lavapipe: identical on owner PC, Win, Linux. Med.
- Window runs the level on real physics; owner input queued; reloads on edit; no console window, fatal box. Low.
- Traversal follows the clip path; limbs kept out (`travessia.md`, `contato.md`). Low.
- Owner tuning `tuning.lua`, `tunable{}` panel (`ajustes-no-editor.md`). Low.
- Follow camera (MGS/MGSV): never through walls, shoulder swap, through the faded character near walls. Low.
- Window menus (`start_menu{}`, pause, `game.finish`); choice = player-0 command. Med.

## Presentation — `apresentacao.md`
- Animation, sound, UI only read the world; sim never reads bones. High.
- Sound: miniaudio, `sound{}` + recorded files, walls muffle (`som.md`). Med.
- HUD `icon{}`; visibility eye (`indicador.md`); see-through triangles (`veu.md`). Low.
- UI: Lua vocabulary + Clay (later); stb_truetype; `panel{}`; translation by key. Med.
- Controls: mouse and pad separate numbers, `controls{}` (`controles.md`). Low.
- Night: hour and lamps feed picture and match (`game.light`); 12 shadowed lamps, no baking yet (`noite-e-luz.md`). Med.

## Animation — `animacao.md`
- ozz + ufbx, owner FBX at load, GPU skin. Med.
- Clip by measured pace, 3-part jump, upper-body arms; other skeletons by bone role; support-hand IK. Low.

## Combat, soldiers, stealth — `combate.md`, `combate-soldados.md`, `missao.md`, `soldados.md`, `furtividade.md`
- Rules in game Lua, locked files by `use()`. Aim = queued eye line; instant rays; health returns; death = restart. Low.
- Soldiers: editor routes; engine sight rays; cover and flank by themselves; navmesh rebuilt by editor. Low.
- Visual effects never use sim random. Low.
- Mission: take keycard, leave alive. Stone (`pedra.md`), cover Q (`cobertura.md`). Low.
- Recast/Detour 1.6.0, stable order, Win × Linux (`navegacao.md`). Low.

## World, art — `mundo-aberto.md`, `pedidos-de-modelos.md`, `materiais.md`
- Perf: never < 30 fps on Steam Deck. High.
- Owner assets outside git; missing → blockout. 1 unit = 1 m, Y up; chunked terrain; Dear ImGui editors. Med.
- Realistic base; modeler = subagent, `docs/pedidos/`; `ART_GUIDE.md` + `DESIGN_GUIDE.md` for an art AI. Med.
- Visual target: the four Command pictures (`alvo-visual.md`). Materials `_N`, `_R` by name. Low.

## Editor, base — `editor.md`, `editor-interface.md`, `muros.md`, `predios-da-base.md`
- In game window (Tab), dev only; writes `placed.lua`; every action a text command, undoable; texts changed by owner in place. Low.
- Terrain brush, roads (`estradas*.md`), water (`agua.md`); one steep limit for all (`terreno.md`). Med.
- Paint per side of a block. Low.
- Fences/walls: points kept, blocks over the ground, gaps, sliding gates by guard-post button; models by `fence_look{}`, swapped only by owner's button (`trade{}`). Climbed from 1.6 m by player only. Med.
- Buildings = piece groups moved whole; `building{}` ready-made, `renew`, levels `building{ of, level }`; saved map versions. Med.
- Shapes: right angles, interest from the vertical; Command 8-sided tower; stairs one piece with ramp (`visao-bases.md`). Med.
- Power network (owner 17/12/2026): lines of poles branch from any pole; buildings join by a connection point; no network = no power. Low.
- Power users (owner 17/12/2026): base lamp posts are poles of a line (`cables{ poles }`), lit by its network; guard post unpowered = gate stuck, soldiers open by hand; buildings only lose lights until resources; tower searchlights own battery; extra generator (fence lamps) = player's choice, with cost (resources stage). Guard post has one connection point; no pole in a point's circle; walls >= 3 m from buildings (guard posts, towers exempt); wire >= 3 m over ground; loose kit models never float (`energia.md`). Low.
- Interiors, light (`predios.md`): generator over modular kit; baked layered light with day/night; content per area. High.

## Language, tools — `nomes-em-ingles.md`, `ferramentas.md`
- Code, Lua, names: English; direction docs terse English; owner texts Portuguese. Med.
- CMake + MSVC/gcc; libs in `third_party/`, big via `tools/download.py`. Low.
- GitHub public, CI Win × Linux + determinism; push never wait; tag green ones next delivery. Low.
- Metrics with limits (raise only with written reason); event-driven cleanup (`FAXINA.md`). Low.
- Engine in `engine/` tagged, games by submodule; prototypes kept as proof (Faroleiros `v0.5`). Med.
- Creation tools never in the shipped game: `GameConfig::editor` (`ferramentas-de-criacao.md`). Low.
- Manager + collaborators (17/12/2026): owner talks to main session; subagents by area; pin with his game open; report "feito" (`colaboradores.md`). Low.
- Terrain generation track (18/12/2026): terrain look -> generator -> Meus mapas/publish, light alongside; player never changes terrain; build zones by the map author; mid-price PC; assets free/bought/AI (`geracao-de-terreno.md`). Med.
- First visual milestone = the Command pictures (18/12/2026), before the generator; canyon pictures later, optional (`alvo-visual.md`, `geracao-de-terreno.md`). Low.
- Puddles where rain falls, auto (brush later); window glass decorative (tall grass too: nobody touches it, crouched inside = unseen, 19/12/2026): sight passes, stops bodies, shot breaks it, bulletproof kind (18/12/2026) (`alvo-visual.md`). Low.
