# See-through shapes in the world (veil) — v0.9.69

- `Overlay::veil`: world triangles (`VeilVertex` pos + rgba). `veil_gpu.cpp`: copied before the scene pass, drawn last inside it; depth test LESS_OR_EQUAL, no depth write, alpha blend, no cull. Shaders `veil.vert/.frag`.
- Gizmos (`gizmos.cpp`) now build veil: filled wedge/disk FILL 0.1 + rim 0.5, terrain-following (max of feet and ground for non-own centers); `arc` = camera-facing ribbon + landing ring. Built in `build_overlay` (needs View eye): not shown while the editor or a menu is open.
- No sorting between veil triangles (all faint; fine for gizmos). Real glass/water would need sorting: later, when asked.
- Picture only: no effect on simulation or determinism.

# Claude's test game (--port) is quiet — v0.9.69
- Owner asked (15/12/2026): no sound, no keyboard/mouse/pad, window never takes focus (`SDL_WINDOW_NOT_FOCUSABLE`, not maximized), mouse never captured. Only the conversation drives it. `app.cpp`.
