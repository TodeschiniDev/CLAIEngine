# CLAIEngine decisions (summary)

One line per decision + cost to reverse (Low/Med/High). Detail: `docs/decisoes/<topic>.md` (read only the topic at hand). Terse English for Claude; owner never reads docs (11/12/2026).

## Foundation — `fundacao.md`
- Engine for Claude to make games in text; 3rd-person action, owner's assets; generic core + specialized layer; one repo per game. Med.
- C++ core; Lua 5.4 locked for logic; no own language; content vocabulary inside Lua. High.
- PC/Steam (Win, Linux, Steam Deck; Proton = plan B); no consoles; Steam Deck = reference machine. Med.
- Single player; multiplayer deferred (09/12/2026); sim separate from picture, copyable state. High.
- Vision (11/12/2026): player bases; invade another's base from a data file, no network at first (`visao-bases.md`). Med.
- Game (15/12/2026, working name ProjetoFOB): invading is the core; lots instead of open world; modular defenses + ready-made buildings that level up and make the resources; robbed up to a cap; studies in parts; two equal factions, seasons, cosmetics; Steam holds bases before any server (`visao-bases.md`, `predios-da-base.md`, `plano-bases.md`). Med.
- Full determinism, kept without multiplayer (bots, bug repro, rewind); components; data in C++, stateless Lua. High.
- SDL3 (window, pad, sound, video); Jolt (physics); permissive licenses only. High.
- Camera: near walls keeps the player's angle and goes through the faded character, as MGSV (v0.9.73, `camera.md`). Low.
- Maps (v0.9.72): rules in `game/`, each place in `game/maps/<name>/` (`map.lua`, placed, terrain, roads, patrols); `--map` (`mapas.md`). Low.
- Saves and levels versioned + migrated; each game pins engine version. High.
- Deferred: engine license; official mods.

## Lua — `lua.md`
- Compiled as C++, fixed hash seed, no os/io/require/load/coroutines, locked globals; stateless behaviors checked at load; object = number, `game.*`. Med.

## Determinism, physics — `determinismo.md`
- Object values (`game.value`/`game.set`, number or text) are state; Lua memory lives there. Med.
- Own math (sin, exp, pow...) in C++ and Lua; no FP contraction. Med.
- Jolt 5.6.0 deterministic, only `physics.cpp` sees it; snapshot = state + Jolt state. High.
- Create/destroy at end of step; engine numbers bodies; restore rebuilds physics. High.

## Conversation, logs, replay — `conversa-e-replay.md`
- Local TCP questions, one line each; world fingerprint. Low.
- One game per port; Claude tests only through `tools/game_test.py` (own port 7788, own folder `ProjetoFOB-teste`: the owner keeps working) (`ferramentas-de-teste.md`, `v0.9.82`). Low.
- Input queue; match always recorded; text replay points to divergence. High.
- In-memory logs (`log N`). Low.
- Claude's eyes: `look`, `frames`, `limbs` by conversation (`olhos-do-claude.md`). Low.

## Picture — `imagem.md`
- SDL3 GPU, Vulkan only; only graphics sees SDL; glTF/FBX; GLSL→SPIR-V; live reload. Low.
- Test photos via lavapipe: identical on owner PC, Win, Linux. Med.

## Viewer — `visualizador.md`
- Window runs the level on real physics; owner plays via input queue; reloads on edit. Low.
- Traversal: body follows the clip path; piece placement from the skin; limbs kept out (`travessia.md`, `contato.md`). Low.
- Owner tuning: `tuning.lua`; `tunable{}` in the panel + clicked-character window (`ajustes-no-editor.md`). Low.
- Test tools: `test_switch{}` (F5-F8; match switches are queued commands = replayable), `gizmo{}` (`ferramentas-de-teste.md`). Low.
- Time bar (editor): last 5 s kept, scrub, redo with the numbers of now, "Ver o lance" loop; poses follow value `pose_time` (`ferramentas-de-teste.md`). Low.
- Follow camera (MGS reference): never through walls, shoulder swap, rises when cramped, wall opens around character (`camera.md`). Low.
- Games have no console window (`claie_no_console`); fatal errors show a box and go to `ultima_sessao.txt`. Low.
- Window menus (`start_menu{}`, pause, `game.finish`); choice = player-0 command. Med.

## Presentation — `apresentacao.md`
- Animation, sound, UI only read the world; player action = queued input; sim never reads bones. High.
- Sound: miniaudio; `sound{}` recipes + recorded files, walls muffle (`som.md`); bought sounds only in game assets. Med.
- HUD pictures `icon{}`; visibility eye (light × crouch × body shown) replaces the light bar (`indicador.md`). Low.
- Veil: see-through world triangles (gizmos, arc); Claude's test game silent, no owner input (`veu.md`). Low.
- UI: Lua vocabulary + Clay (later); stb_truetype; `panel{}`; translation by key. Med.

## Controls, night — `controles.md`, `noite-e-luz.md`
- Mouse and pad steer with separate numbers (turn, tilt, aiming, pad dead zones, curve): `controls{ mouse, pad }` (`controles.md`). Low.
- Night: the hour and the lamps feed picture and match alike (`game.light` 0..1); 12 lamps with own shadows per frame, no baking yet (`noite-e-luz.md`). Med.

## Animation — `animacao.md`
- ozz-animation + ufbx: owner FBX read at load; GPU skin; presentation only. Med.
- Clip chosen by motion (clip pace measured), 3-part jump, armed full body or upper body; poses (`pose`, `pose_rate`). Low.
- Other skeletons mapped by bone role (Mixamo, Unity, Unreal), like Unity Humanoid. Med.
- Support hand IK: grip point/turn in game, natural angle from clip. Low.

## Combat, mission — `combate.md`, `combate-soldados.md`, `missao.md`
- Rules in the game's Lua, split in locked files by `use("file")`. Low.
- Aim = eye line sent as an input command; bullets = instant rays. Health comes back away from fire; death = restart. Low.
- Soldiers find cover and flank by themselves, no cover points to place; path map remade on closing the editor. Low.
- Picture and sound (flash, marks, recoil) never use the sim's random; recoil enters only through the aim command. Low.
- Mission: take the keycard, leave the circle alive. Low.

## Navigation, first game — `navegacao.md`, `primeiro-jogo.md`
- Recast/Detour 1.6.0; navmesh built at load, stable order; Win × Linux. Low.
- Faroleiros done (`v0.5`), own repo, engine submodule at tag. Med.

## Open world (phase 2) — `mundo-aberto.md`
- Perf: max possible; never < 30 fps on Steam Deck (33 ms). High.
- Owner assets outside git; missing asset → blockout (tests/CI run so). Med.
- 1 unit = 1 m, Y up; FBX (ufbx) with textures, .glb color only; chunked heightfield terrain; Dear ImGui in editors. Med.
- p5: chunked `terrain{}`, batching, `character{}`, `camera{}`. Med.

## Art — `pedidos-de-modelos.md`, `materiais.md`
- Realistic base; REQ/ENG requests to modeler chat (`docs/pedidos/`), headless vitrine; `docs/ART_GUIDE.md` (technical) + `docs/DESIGN_GUIDE.md` (game, building levels) = for an art AI; update when these change. Med.
- Stairs: one piece, steps to see and a ramp to walk (17/12/2026, `visao-bases.md`). Low.
- Visual target (owner, 16/12/2026): the four Command pictures; gaps listed in `alvo-visual.md`. Low.
- Materials: `_N` normal, `_R` roughness by name; sky light by direction, ground-colored from below. Low.

## Editor — `editor.md`
- Inside game window (Tab), dev PC only; writes `game/placed.lua`; every action is a text command, undoable. Low.
- Terrain rules + brush; roads (`estradas.md`, `estradas-encontros.md`); water (`agua.md`). Med.
- Editor UI (`editor-interface.md`): icons, context panels, help behind "?", Unity shortcuts; owner's next steps and notes. Low.
- Steep ground: one limit for player and soldiers, crossed arrows show it; brush clears trees and rocks (`terreno.md`). Low.
- Paint per side of a block, as a thin sheet (`editor.md`). Low.
- Walls and fences: points kept, blocks derived over the ground, gaps for gates (`muros.md`). Med.
- Gates: leaf slides in a fence gap, worked by a button inside a guard post (owner); shut = polygons off in the path map; ready-made buildings by `building{}` (`muros.md`). Soldiers open them on their way; `renew` swaps a placed building for the newest. Low.
- Editor texts: the owner changes them in place (Ctrl+click, `planning/texts.txt`), Claude moves them into the code (`editor-interface.md`). Low.
- Fence models (`fence_look{}`): picture only, blocks stay as collision; old maps change blocks for models by the owner's button (`trade{}`), never by Claude. Low.
- Fences, walls and gates from 1.6 m up are climbed by the player, never by soldiers; no friction against walls; touching gaps = one wide gate (`travessia.md`, `muros.md`). Low.
- Building shapes: right angles, interest from the vertical; Command = eight-sided tower, intel in the 360-degree room on top, real stairs (`visao-bases.md`). Med.
- Buildings = groups of pieces, moved whole; saved versions of a map (`editor.md`, `mapas.md`). Med.

## Slice 1 — `fatia-1.md`
- Stealth (owner, 10/12/2026): occupied city, recover intel (keycard, exit by the edge alive = win); soldiers only; alarm = flee or fight; free approach; order: soldiers, stealth, mission, combat, night, buildings. Med.
- Step 1 (v0.9.4): `kit{}`, textures, shadows, box collision files. Step 2 to `v0.9.9`. Med.

## Soldiers — `soldados.md`
- Editor routes become soldiers; engine says how much it sees (physics rays); brain in game Lua. Low.
- Paths: navmesh of a city square (ground + pieces), rebuilt by editor. Low.

## Stealth player — `furtividade.md`
- Keys → commands; stance/pose pick animation; low-target sight; rules in Lua. Low.
- Stone: hold G shows exact arc, let go throws; noise/dark lamp draws soldiers (`pedra.md`). Low.
- Cover: Q/Y, glued slide, peek at ends, aim leans out; Q/E no longer turn camera (`cobertura.md`). Low.

## Buildings, interiors, light — `predios.md`
- Building generator over modular kit with curves; decals; many interiors by resident story; generate once, owner retouches. High.
- Baked layered light with continuous day/night. High.
- Engine for one person and teams: content per area, generated files outside git. Med.

## Language — `nomes-em-ingles.md`
- Code, folders, Lua vocabulary, game names: English (07/12/2026). Direction docs: terse English (11/12/2026). Conversation, owner-facing texts and scripts: Portuguese. Med.

## Tools — `ferramentas.md`
- CMake + MSVC/gcc; `compilar.bat` for owner; libs in `third_party/`, big ones via `tools/download.py`. Low.
- GitHub public (CI: Win × Linux + determinism). Push, never wait; read last run before next push; tag green ones in the next delivery. Low.
- Metrics with limits; raise a limit only with written reason. Low.
- Engine in `engine/` with tags, games by submodule (Med); prototypes kept as proof; event-driven cleanup (`FAXINA.md`). Low.
- Creation-only tools (editor, F3, F5-F9...) never in the shipped game: one switch `GameConfig::editor`, `app/creation.*` (`decisoes/ferramentas-de-criacao.md`). Low.
- 17/12/2026 Manager + collaborators: owner talks only to the main session; it starts subagents (readers, makers in worktrees via `tools/worker.py`), split by area, one delivery per batch. His game stays open on install (pin renames the running exe). Small requests without asking; report "feito". `decisoes/colaboradores.md`. Low.
