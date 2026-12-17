# Periodic cleanup

When: by event, not calendar.
1. End of each phase in `COBERTURA.md`.
2. Metrics warn: > 60 commits since the last cleanup (many deliveries a day).
3. A document metric warns.

Steps (in order; note changes in the commit):
1. `DECISOES.md` true to `decisoes/`; nothing twice; short lines.
2. `CLAUDE.md` short and true (state, paths, rules).
3. `COBERTURA.md`: right states.
4. Prototype READMEs: right numbers and commands.
5. Metrics warnings: fix, or justify in `decisoes/ferramentas.md`.
6. Claude memory: drop old and duplicate.
7. Code: files growing too much, dead code, duplication.
8. Recorded risks: any urgent now? Tell the owner.
9. Close: commit "Faxina N" tagged `faxina-N` (resets the count) + one history line below.

## History (older in git: `git log --grep Faxina`)
- Faxina 11 (17/12/2026, 62 commits: walls, gates, buildings, levels, generator, power lines, recorded tests, listener): DECISOES 11.1 -> 6.6 KB (merged, Slice 1 history dropped), CLAUDE.md 3.9 -> 3.0 KB, COBERTURA power lines; `ferramentas-de-teste.md` split (`testes-do-dono.md`); kept warnings justified in `ferramentas.md`; memory: stale risks note dropped; ProjetoFOB `crossing.lua` 373 -> 228 (`ahead.lua`). Risks: `app.cpp` 300, `physics.cpp` 299, `fence.cpp` 289 at the limit: split on next growth.
- Faxina 10 (15/12/2026, owner asked "geral e profunda"): all 22 Portuguese decision docs + `assets.md` to terse English, stale facts fixed (public repo/CI, Q/E, stone/cover done, `_R` used); DECISOES regrouped under size limit; memory converted, stale camera item dropped; engine code comments to English (~170 lines), HUD vocabulary to `lua_hud.cpp`, `PlayerInput::pressed()`; Fatia1 `tactics.lua` 305 → 233 (`flank.lua`), CLAUDE.md file map. No dead code found. Risks: `app.cpp` (295, one long `window()` loop), `camera_rig.cpp` 290, `commands.cpp` 289 near the 300 limit: split on next growth.
- Faxina 9 (14/12/2026, 30 commits: combat 1-4, mission, editor UX, camera, time bar, crossings): `app.cpp` 296 → 282 (`eyes.cpp`); Fatia1 split (`soldier.lua`, tests in 3 files); unused functions out; `combate-soldados.md`; DECISOES shorter, combat section; Fatia1 CLAUDE.md rewritten (it still said to put copies back); p5 README without the old editor manual. Old Portuguese details (25 files) still converted only when touched. Risks: none urgent.
- Faxina 8 (11/12/2026): direction docs in terse English; CI rule (push, don't wait).
