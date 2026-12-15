# Materials (realistic art)

Claude's decision, owner asked 10/12/2026 ("relief", then "shine"), within the realistic direction (`pedidos-de-modelos.md`).

## Relief: `_N` maps (v0.9.28)
- Bends light per pixel, shape unchanged. Reverse: Low.
- Format: OpenGL (green up), as ambientCG and the owner's kit. PNG or JPG.
- Lookup: roads `<texture>_N.png` in the road textures folder; FBX: map the material points to, else by name beside the color: `X_N`, or `X_Albedo/_BaseColor/_Color/_Diffuse` → `X_Normal`; none = flat (old photos unchanged).
- No mesh tangents: frame from screen-space derivatives of position and uv in the shader (no mesh/importer change; some math per pixel). First version was flipped; test caught it.
- Test `test_relief.cpp`: flat map = no change; tilted to sun lighter, away darker, both axes.

## Shine: `_R` maps (v0.9.29, owner)
- Sun highlight moving with view + some sky at grazing angles. Smooth (`_R` dark) strong and tight; rough almost none. Reverse: Low.
- Normalized Blinn-Phong + Fresnel (paint, wood; no metal map). Same scale as engine diffuse (no /π) or it vanishes.
- Lookup as relief: material's map, or `X_R` / `X_Albedo` → `X_Roughness`; roads `<texture>_R.png`. None = no shine.
- Showcase photo `contra_o_sol`. Test: smooth at reflection angle lighter; rough barely.
- Road `_R` maps came with REQ-03 (accepted 10/12/2026).

## Sky light by direction (v0.9.30, owner)
- Ambient no longer equal from all sides: up = old strength + sky tint; down = 55%, earth color (ground bounce); walls ~78%. Reverse: Low (one function in `lighting.glsl`).
- Ground not brightened: it fills most of the screen; would blow out whites and change every game.
- Sky color relative to sky brightness: night not darkened twice; tone follows weather and hour.
- Applies to scenery, pieces, terrain, characters (all use `shade`). Test in `test_relief.cpp`.
- Down color from the ground (v0.9.31, owner): mean ground color in 30 m around terrain focus (player), 5×5 samples, same rules as drawing (`ground_color` in `terrain_color.cpp`); relative to brightness (tone, not strength). No terrain: fixed earth tone. One color per scene, not per pixel (per pixel needs a ground texture map). Editor away from player: player's ground.

## Not done
- `_AO` crevice shadow, metal `_M`, road textures in the down color (now flat asphalt). Each changes every scene: owner decides first.
