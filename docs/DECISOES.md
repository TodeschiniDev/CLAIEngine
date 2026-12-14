# CLAIEngine decisions (summary)

One line per decision + cost to reverse (Low/Med/High). Detail: `docs/decisoes/<topic>.md` (read only the topic at hand). Terse English for Claude; owner never reads docs (11/12/2026).

## Foundation — `fundacao.md`
- Engine for Claude to make games in text; 3rd-person open-world action, owner's assets; generic core + specialized layer; one repo per game. Med.
- C++ core; Lua 5.4 locked for logic; no own language; content vocabulary inside Lua. High.
- PC/Steam (Win, Linux, Steam Deck; Proton = plan B); no consoles; Steam Deck = reference machine. Med.
- Single player; multiplayer deferred (09/12/2026); sim separate from picture, copyable state. High.
- Vision (11/12/2026): player bases; invade another's base from a data file, no network at first (`visao-bases.md`). Med.
- Full determinism, kept without multiplayer (bots, bug repro, rewind); components; data in C++, stateless Lua. High.
- SDL3 (window, pad, sound, video); Jolt (physics); permissive licenses only. High.
- Saves and levels versioned + migrated; each game pins engine version. High.
- Deferred: engine license; official mods.

## Lua — `lua.md`
- Compiled as C++, fixed hash seed, no os/io/require/load/coroutines, locked globals. Med.
- Stateless behaviors checked at load (upvalues: _ENV or functions only); errors that teach. Med.
- Border: object = number, `game.*` functions, behaviors by name. Med.

## Determinism, physics — `determinismo.md`
- Object values (`game.value`/`game.set`, number or text) are state; Lua memory lives there. Med.
- Own math (sin, exp, pow...) in C++ and Lua; no FP contraction. Med.
- Jolt 5.6.0 deterministic, only `physics.cpp` sees it; snapshot = state + Jolt state. High.
- Create/destroy at end of step; engine numbers bodies; restore rebuilds physics. High.

## Conversation, logs, replay — `conversa-e-replay.md`
- Local TCP questions, one line each; world fingerprint. Low.
- One game per port; Claude tests only through `tools/game_test.py` (own port 7788, copy, build, pid check) (`ferramentas-de-teste.md`, `v0.9.50`). Low.
- Input queue; match always recorded; text replay points to divergence. High.
- In-memory logs (`log N`). Low.
- Claude's eyes: `look`, `frames`, `limbs` by conversation (`olhos-do-claude.md`). Low.

## Picture — `imagem.md`
- SDL3 + SDL_GPU, Vulkan only for now; only graphics sees SDL (metrics list). Low.
- Test photos via lavapipe: identical on owner PC, Win, Linux. Med.
- `attachment{}` (draw-only, may glow), `light{ edge }`, `game.in_beam`. Low.
- glTF 2.0 (cgltf); GLSL→SPIR-V (glslang); live reload of models and shaders. Low.

## Viewer — `visualizador.md`
- Window runs the level on real physics; owner plays via input queue; reloads on edit. Low.
- Traversal (barrier, window, glass break, plain wall climb): Unreal skeleton; `game.ray`, `game.solid`, `game.swap`; body follows the clip's path (read by `tools/clip_paths.py`) unstretched, square to the face; pose `from`; in-place hips over the body; depth ray counts only the piece (`travessia.md`). Where the piece falls is calculated from the skin (`crossing_fit`); limbs kept out of every piece (`contato.md`). Low.
- Owner tuning: `tuning.lua` (`tuning{}`, `game.tuning`); `tunable{}` in panel + clicked-character window (`ajustes-no-editor.md`). Low.
- Test tools: `test_switch{}` (F5-F8, panel boxes, `switch NAME`; match switches go through the input queue = replayable) + `gizmo{}` cone/circle dots from object values (`ferramentas-de-teste.md`, `v0.9.42`). Low.
- Time bar (editor, panel Ajustes): last 5 s kept (snapshot per step + inputs, app only); scrub frame by frame, "Refazer daqui" replays same inputs with current tunables; leaving the editor plays on from the frame shown (recording cut). Poses follow value `pose_time` (exact frame when going back). Crossing numbers = tunables (`ferramentas-de-teste.md`, `v0.9.46`). Live: a number changed on a pose frame replays that pose at once; "Ver o lance" loops it (slow option) (`v0.9.48`). Low.
- Follow camera: the eye is a ball that never goes through anything, changes shoulder by a wall, rises when cramped; sweep tests (`camera.md`, `v0.9.51`). Low.
- Camera like MGS (owner's main reference): eye height capped over the player (`top`), tilting up brings it closer; camera{} numbers may name tunables (panel); peeking later as an action (`camera.md`, `v0.9.49`). Low.
- Games have no console window: `claie_no_console(target)`; errors that close the game show a box (not with `--port`/`--photo`) and go to `ultima_sessao.txt`; owner opens by desktop shortcut straight to the exe (`v0.9.53`). Low.
- Window menus (`start_menu{}`, pause, `game.finish`); choice = player-0 command. Med.

## Presentation — `apresentacao.md`
- Animation, sound, UI only read the world; player action = queued input; sim never reads bones. High.
- Sound: miniaudio (testable without speakers). Med. Code sounds: `sound{}` recipes (layers), `game.sound`, with a place. Med.
- UI: Lua vocabulary + Clay (later); stb_truetype; `panel{}`; translation by key. Med.

## Animation — `animacao.md`
- ozz-animation + ufbx: owner FBX read at load; GPU skin; presentation only. Med.
- Clip chosen by motion (clip pace measured), 3-part jump, armed full body or upper body; poses (`pose`, `pose_rate`). Low.
- Other skeletons mapped by bone role (Mixamo, Unity, Unreal), like Unity Humanoid. Med.
- Limbs kept out of a crossed wall: body shift + IK each frame, no new clips (`contato.md`, `v0.9.54`, trial: climb only). Low.
- Camera goes through the climbed wall, which opens around the character (`camera.md`, `v0.9.55`). Low.
- Combat: aim = eye line sent as an input command, bullets = instant rays in Lua, rules in the game (`combate.md`, `v0.9.56`). Low.
- Player health comes back by itself away from fire; death = restart the match; numbers are tunables (`combate.md`, `v0.9.58`). Low.
- Soldiers take cover and flank (rules in the game, no cover points to place); path map remade on closing the editor (`combate.md`, `v0.9.60`). Low.
- Mission: take the keycard (F), leave the circle around its place alive; rules in the game (`missao.md`, `v0.9.59`). Low.
- `use("file")`: a game's Lua rules split in locked files, still no hidden state (`combate.md`). Low.
- Support hand IK: grip point/turn in game, natural angle from clip. Low.

## Navigation — `navegacao.md`
- Recast/Detour 1.6.0; navmesh built at load, stable order; compared Win × Linux. Low.

## First game — `primeiro-jogo.md`
- Faroleiros (owner): melancholic, simple shapes + light, ~10 min night. Own repo, engine submodule at tag; done 12/11/2026 (`v0.5`). Med.

## Open world (phase 2) — `mundo-aberto.md`
- Perf: max possible; never < 30 fps on Steam Deck (33 ms). High.
- Owner assets outside git; missing asset → blockout (tests/CI run so). Med.
- 1 unit = 1 m, Y up; FBX (ufbx) with textures, .glb color only; chunked heightfield terrain; Dear ImGui in editors. Med.
- p5: chunked `terrain{}`, batching, `character{}`, `camera{}`. Med.

## Art — `pedidos-de-modelos.md`, `materiais.md`
- Realistic base; REQ/ENG requests to modeler chat (`docs/pedidos/`), headless vitrine. Med.
- Materials: `_N` normal, `_R` roughness by name; sky light by direction, ground-colored from below. Low.

## Editor — `editor.md`
- Inside game window (Tab), dev PC only; writes `game/placed.lua`; every action is a text command, undoable. Low.
- Terrain rules + brush; roads (`estradas.md`, `estradas-encontros.md`); water (`agua.md`). Med.
- UI (`editor-interface.md`): icons, panels by context, closed sections, help behind "?", names for newcomers; piece follows the mouse before placing, stacks; free layout per person; Unity shortcuts. Low.

## Slice 1 — `fatia-1.md`
- Stealth (owner, 10/12/2026): occupied city, recover intel (keycard, exit by the edge alive = win); soldiers only; alarm = flee or fight; free approach; order: soldiers, stealth, mission, combat, night, buildings. Med.
- Step 1 (v0.9.4): `kit{}`, textures, shadows, box collision files. Step 2 to `v0.9.9`. Med.

## Soldiers — `soldados.md`
- Editor routes become soldiers; engine says how much it sees (physics rays); brain in game Lua. Low.
- Paths: navmesh of a city square (ground + pieces), rebuilt by editor. Low.

## Stealth player — `furtividade.md`
- Keys → commands; stance/pose pick animation; low-target sight; rules in Lua. Low.

## Buildings, interiors, light — `predios.md`
- Building generator over modular kit with curves; decals; many interiors by resident story; generate once, owner retouches. High.
- Baked layered light with continuous day/night. High.
- Engine for one person and teams: content per area, generated files outside git. Med.

## Language — `nomes-em-ingles.md`
- Code, folders, Lua vocabulary, game names: English (07/12/2026). Direction docs: terse English (11/12/2026). Conversation, owner-facing texts and scripts: Portuguese. Med.

## Tools — `ferramentas.md`
- CMake + MSVC/gcc; `compilar.bat` for owner; libs in `third_party/`, big ones via `tools/download.py`. Low.
- GitHub public (free CI: Win × Linux + determinism). Push and don't wait; read last run before next push; tag only after success, so in the next delivery, never by waiting (11/12/2026, again 13/12). Low.
- Metrics with limits; raise a limit only with written reason. Low.
- Engine in `engine/` with tags; games use it by submodule. Med.
- Prototypes stay as executable proof. Low. Event-driven cleanup (`FAXINA.md`). Low.
