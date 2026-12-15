# Presentation: animation, sound, UI

Decided on paper 11/11/2026 (known solutions, no prototype). Sound and text in code 12/11/2026 (Faroleiros milestone 3); animation 08/12/2026. Each library enters only when a game needs it, license in `docs/LICENCAS.md`, release ≥ 2 weeks old.

## Shared rule (High)
- Animation, sound, UI are **presentation**: read the world, never change it. Need not be cross-platform deterministic.
- Anything the player does in menus/screen that changes the match becomes a **queue input** (same path as replay and robots).
- Simulation never reads animation bones: hit timing and areas are Lua data, counted in steps.
- Simulation reports events per step in an output list (e.g. "hero step", "door opened"); sound/UI react. Not part of state.

## Character animation
`animacao.md`.

## 3D sound: miniaudio 0.11 (public domain / MIT-0). Med.
- Single file, widely used, maintained; mixing, 3D (volume/side by position, Doppler), streamed music; MP3/FLAC/WAV built in, Vorbis via stb_vorbis. Works on Deck.
- Headless test: miniaudio renders to a file. Claude can't hear: asks in text (left/right volume over time, which sounds played at step N).
- Later if needed: Steam Audio (Apache 2.0).
- In code (12/11/2026, 0.11.25): **recipe sounds** in the level (`sound { kind = "tone" | "noise", ... }`); `game.sound(name)` writes the output list (`pending_sounds`, outside state), window plays. `synth.cpp` makes samples; tests measure numbers (length, peak, mean volume, roughness, loop seam); conversation answers `sounds`. Only `audio.cpp` sees miniaudio. Files and 3D later in `som.md`.

## UI, fonts, translation. Med.
- Screens in Lua vocabulary, laid out by Clay 0.14 (zlib, layout only), drawn by our video.
- Text: **stb_truetype** (public domain, one file), chars 32–255 (Portuguese accents) in an atlas, drawn by a 2D pass (`overlay_gpu.cpp`). Changed from SDL_ttf (12/11/2026, owner OK): FreeType + HarfBuzz are big, only for complex scripts; back to SDL_ttf if translated to one (Low). Font Atkinson Hyperlegible (OFL).
- Pieces: `panel{}` (label + bar/text), `icon{}` pictures (`indicador.md`), menus (`overlay{}`).
- Claude asks `overlay` via conversation: visible buttons and texts, no photo. Tests drive menus by inputs.
- Translation: texts by key in per-language Lua tables (`strings{}`), Portuguese first, fallback to Portuguese; test flags missing keys.
- Dropped: RmlUi (HTML/CSS = a second language; reconsider if menus get complex); Dear ImGui only for internal tools.
