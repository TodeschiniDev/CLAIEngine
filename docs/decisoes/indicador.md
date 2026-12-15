# Visibility eye (HUD pictures) — v0.9.71 (owner 15/12/2026: one indicator, a symbol, not a bar)

- Engine: `icon{ object, value, images = {...}, colors = {...}, x, y, size }` (`lua_hud.cpp`, `Icon` in presentation.h): value 0..1 split in equal parts picks the image; missing value = hidden. Drawn as `Overlay::Picture` (after rects, before texts) with `picture.frag` (RGBA × tint), textures read once from the game's assets folder (`Video::load_pictures`, via Drawer). Test `test_hud.cpp`.
- Game: `night.step` sets `seen` = light part (same formula as soldier sight, normalized by LIT_RANGE at night) × CROUCH_RANGE if crouched × (0.25 + 0.75 × body shown). Body shown = free rays (3 heights × 8 sides, 8 m) every 6 steps (value `shown`).
- Eye replaces the "Luz em você" bar (lit still computed, used by soldiers). Placeholder art: `ProjetoFOB/assets/hud/eye_0..2.png` (made by Claude, tracked in git; owner may replace).
- Measures exposure, not whether a soldier is watching (soldier balls do that).
