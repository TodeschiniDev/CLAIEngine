# Foundation: purpose, languages, platforms, single player, libraries, data, process

Decided 11/11/2026 (research chat started in the bussola project).

## Purpose
- Engine for Claude to make games with the owner: all text, headless tests, photos on demand, replay, questions to the running game. Not competing on features with Godot/Unity; the edge is the way of working.
- Scope changed 07/12/2026 (owner): specialize in **3rd-person action, medium open world** (fight, shoot, drive, explore; GTA/MGS inspiration, not their scope). Claude makes code + **tools** (terrain, level, city), used by owner and Claude alike; owner brings assets and builds content. Blockout swapped for final assets without redoing rules. Core stays generic; specialization is a layer on top. Out: BotW/GTA scale, (then) realistic look — realistic art later chosen (`pedidos-de-modelos.md`).
- Owner's experiment: does an AI-made engine beat Unity (built for humans)? He runs another Unity project with Claude; compare at milestones.
- Engine for several games, each in its own repo. Something enters the engine only when two games need it. Med.

## Languages
- Core C++. High.
- Game logic Lua 5.4 standard: no LuaJIT (banned on consoles), locked (no clock, files, anything nondeterministic). High.
- No own language (Claude would relearn it each chat).
- Content mini-languages as Lua vocabulary, half-page manual, errors that teach (e.g. `room { 10, 8, port = "north" }`). Med.

## Platforms
- PC/Steam: Windows, Linux, Steam Deck; Mac if worth it. Med.
- Consoles dropped (company, approval, kits). Cheap care kept: separate platform layers, permissive licenses (MIT/BSD/zlib/Apache 2.0, no GPL), pad as main input.
- Deck also runs the Windows build via Proton (owner, 07/12/2026): plan B. Vulkan direct, little to translate.
- Performance reference: Steam Deck. Low. Owner has none; may borrow: then run tests, `--medir`, prototype 3 window.

## Single player (owner)
- Network multiplayer out (07/12/2026) for open-world speed. **Deferred, not dropped** (09/12/2026): keep door open to online co-op 2–4 (rollback on determinism). Same-screen two players still possible (Faroleiros).
- Kept: simulation apart from picture; whole state copied/restored fast (saves, replays, rewind, robots). High.

## Simulation
- Full determinism: fixed step, seeded random, own math functions, Jolt cross-platform deterministic. Each version: Windows and Linux reach the same result. High.
- Kept without multiplayer (07/12/2026): replays, robots, reproducing owner's bugs, rewind. Win×Linux equality already paid and checked by CI; loosening it closes online co-op: tell owner first.
- Scene: objects with components; data in C++; Lua only behavior, no own state (state copy). Iterate in defined order (never `pairs` order). High.

## Libraries
- SDL3: window, input, sound, video (SDL_GPU over Vulkan/DX12/Metal). High. Jolt: physics. Med.
- New library only with permissive license, recorded in `docs/LICENCAS.md`.

## Data
- Saves and levels versioned with migration (bussola's `migrar()` model). High. Each game pins its engine version. Med.

## Process
- Coverage list (`COBERTURA.md`), decision log with reverse cost, fresh-context reviewer, pre-mortem, early throwaway prototype. Event-driven cleanups; layered docs.

## Deferred
- Engine's own license: only if shared. Official mods: base ready (locked Lua); decide in first game.
