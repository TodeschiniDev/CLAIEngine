# Locked Lua and the C++/Lua boundary

Proven in prototypes 1 and 2 (11/11/2026).

- Lua 5.4.9 compiled as C++: script errors become exceptions, C++ cleanup not skipped. Low.
- String hash seed fixed at 0 (`lua_config.h`): else internal order (and `pairs`) changes per run. Still never rely on `pairs` order. Low.
- Removed: os, io, package/require, debug, load, dofile, loadfile, print, rawset, collectgarbage, math.random/randomseed, coroutines (uncopyable state). Med. (Game modules via engine `use()`.)
- `math.sin/cos/tan/asin/acos/atan/exp/log` and `^` use own math (`determinismo.md`). Med.
- New globals error; `game`, `math`, `string`, `table`, `utf8`, `_G` locked against new keys and metatable swaps. Known hole: overwriting an existing function (e.g. `math.floor`); review before mods. Med.
- Stateless behaviors checked at load: may only use `_ENV` and functions that also comply; constants via `local X <const> = scalar` (one per line). Errors say what to do. Med.
- Boundary: Lua gets the object as a number (`self`); `game.*` functions; behaviors by name `behavior("name", function(self) ... end)`. Med.
- Level vocabulary with teaching errors (example of the right way). Low.
- Cost: 500 objects with behaviors, 0.13 ms/step (0.28 ms on CI).
