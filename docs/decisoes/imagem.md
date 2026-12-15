# Graphics: video, test photos, 3D models, reload

Proven in prototype 3 (11/11/2026, `prototipos/p3-imagem/`).

- Video: SDL3 3.4.18 SDL_GPU, Vulkan only for now (Win, Linux, Deck). DX12/Metal later (need SDL_shadercross). Only `video.cpp` and `input.cpp` see SDL (metrics rule). Low.
- Test photos on a software GPU (lavapipe/Mesa), no window (SDL offscreen). Test mode checks the device is "llvmpipe", fails otherwise. Med.
- Proof: 96-triangle robot from two angles, pixel-identical on owner PC (Mesa 26.2.5), GitHub Windows and Linux (Ubuntu Mesa). Real GPU (RTX 4080) differed by 1 tone in 78% of pixels: test photos never use the GPU.
- Compare tolerance: 2 tones on ≤ 0.5% of pixels (margin for Mesa updates; measured 0). `testes --diferencas` measures; failing photo saves current + diff mask in `build/fotos_falhas/`. Intended change: `testes --atualizar-fotos`.
- Shaders GLSL → SPIR-V by glslang 16.6 at build, and by the game when they change. Shader error keeps the old one and shows the line.
- glTF 2.0 via cgltf 1.15 (and FBX, `animacao.md`). Errors explain what's missing.
- Live reload: game watches file dates (models, shaders) every 0.5 s.
- Traps: Vulkan loader on Windows rejects `/` in paths; ignores `VK_DRIVER_FILES` in admin programs (CI registers lavapipe in the registry); lavapipe file name differs between Linux distros.
- Big deps (SDL3 16 MB, Mesa 66 MB, glslang) out of git: `tools/download.py` downloads and checks hashes. Small ones (cgltf, stb) in `third_party/`. Low.
- Undecided: packaging art for the shipped game. When there is a game to ship.

## Attachments, glow, light edge (12/11/2026, owner: lantern had to "make sense")
- `attachment { object, shape, size, x, y, z, color, glow }`: draw-only piece on an object, no physics. `glow = 1` self-lit (4th color number mixes pure and lit color).
- `light { edge = 0.2 }`: full strength until the last 20% of range, then falls: sharp ground disk, so "inside the light" rules are visible. No edge = smooth falloff.
- `game.in_beam(self)`: is the `beacon{}` beam on the object this step? Uses own math (changes the match), bright core only; fuel is the game's business.
