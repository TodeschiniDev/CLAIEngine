# Visual target (owner, 16/12/2026)

Owner: keep the four Command pictures "as reference for what we want with the engine". Judge every picture change against them.
- Files: `ProjetoFOB/references/visual_target/command_{day,dusk,hall,top}.jpg` (private repo). Originals + Blender scripts: `inbox/conceito-comando/` (backup). Made offline in Blender Cycles (path traced, 10-50 s each): the look is the goal, not the method. Characters in them are stand-ins; banners and "C-01" are filler.
- Order: was gameplay first (`visao-bases.md`). **18/12/2026: owner made these the first visual milestone** of the terrain track (`geracao-de-terreno.md`); the canyon pictures are a later, optional target. Realtime gets close, not equal (Cycles 10-50 s per picture; game 60 per second): indoor light and reflections approximated.

## What the pictures have and the engine lacks (by gain; Claude's estimate, not measured)
1. Light indoors: bounce of lamps and sky through windows. Today flat ambient + 12 nearest lamps: walls off the cone go dark, far rooms fade out (seen in the Command hall, 16/12/2026). First candidate: baked bounce per building, or a light grid; more lamps.
2. Contact shade in corners (ambient occlusion).
3. Film-like exposure and highlights: HDR + tone curve, glow around lamps.
4. Wet ground and glass: reflections (puddles, windows). `_R` exists, only sun and sky shine.
5. Fog with light in it: beams, dusk haze. Today distance fog only.
6. Concrete, metal with relief on all pieces: `_N`/`_R` exist, the building kits need them.
7. Denser pines, grass; people with gear (art, modeler).
- Reference machine: mid-price PC (owner 18/12/2026, was Steam Deck 30 fps): each item needs a measured cost there or a switch. Terrain track: `geracao-de-terreno.md`.

## Progress (18/12/2026; latest state at the end)
- Done: HDR + tone shoulder + bloom; soft sun shadows; SSAO; gradient sky, sun/moon disk, twilight band, clouds, far mountains painted on the sky (far_hills); haze tinted by sun; concrete grain on blocks; wet ground + puddles mirroring (screen space); night-lit blocks (archetype lit/lit_glow: light strip). All environment{} knobs, number or tunable (group Luz).
- Judge: map `vitrine` (Command facing the sun, props, lamps) + `python tools/look_compare.py` (game vs reference, day/dusk).
- Open: windows (glass = solid piece: blocks sight/vaulting, owner decides; or draw-only pieces, engine work); indoor light (12 shadowed lamps max); facade detail = modeler; color grading.
- Owner 18/12/2026 (vitrine): likes wet ground/puddles, sky; puddles everywhere (indoors, on tables) = wrong, plan first; self-reflection of player odd; clouds look like blurred smears at times, want volume; models + textures needed to compare (modeler).
- Puddle proposal (awaiting owner): auto = rain map from above (shadow-map-like, roofed = dry) + outdoor ground only (terrain/road/yard, not on pieces) + low spots + no slopes; later editor brush (add/remove, wet areas). SSR miss fallback: local dark, not bright sky.
- Owner 18/12/2026 decided: puddles auto (done v0.9.125: rain square in shadow map, pieces from above = roof; ground square = low spots; brush later). Glass: decorative, sight passes, blocks bodies, shot breaks it, bulletproof kind stops shots (done: Archetype glass 1/2, drawn in ghost pass, sight skips glass bodies; game: block_glass, combat.lua). Melee/dive through panes: not yet (kit windows only).

## State (19/12/2026)
- Owner rejected the kit Command's structure: the BLOCK Command (vitrine, group "Comando", middle 0 20 0) is the right one; the pictures were made from it. Work only there. Kit Command deleted 19/12 (his yes); git 68d9314 has it.
- Blocks take textures: `archetype{ texture, tile, tile_up }` (world place, _N/_R beside it); `rail = true` = block seen as posts + bars, collides whole, sight and bullets pass. Game: `block_tex_wall/floor/trim/steel/olive/stairs/stairs_open`, `block_rail` (level.lua). Usable on the other five buildings.
- `tools/models/command_look.py <placed.lua>`: archetypes of v_*, furniture, tower glass (cd_*, remade each run: don't rerun over his edits). `command_dress.py` (Blender headless): one model `SM_Base_Command_Dress` = frames, sills, ribs, plinth, copings, beams, pipes; only seen (hand .col = a crumb); rerun it when walls or panes move. `_Dress` in the name opens with the camera cut.
- Kit stairs (Metal, Concrete, Steps): hand-written ramp .col (fitted boxes blocked them).
- Glass: each face passes 85 %, mirrors 7 % (more at a slant). Pane in a hole: jump = dive through and break, attack = break, bulletproof = refused (`ahead.lua` pane_ahead).
- Grass: `environment{ grass }` 0..1 (map.lua `grass`; vitrine 0.7, others 0), `graphics/grass.*`: tufts 60 m around, patches, none on roads/slopes/under pieces, no wind, no shadow, hides nobody.
- `tools/walk_tour.py x,z[,y][:photo] ...`: walks the player through places, says where it got stuck. All stairs of the block Command walked 19/12.
- Smooth picture: no MSAA (post reads depth). `environment{ smooth, picture_scale }` (knobs SMOOTH 1, PICTURE_SCALE 1.5, group Luz): tone pass -> edges smoothed on the finished colors (`smooth.glsl`, FXAA idea), scene drawn 1..2x larger and brought down. Weak PC: scale 1. His card (4080 Super) barely notices 2. Moving thin things may still shimmer (no temporal pass).
- Beacon: `beacon{ archetype, x, y, z, bulb, air }` = on the first piece of that kind; `air` = beam seen in the haze at night (`beam.glsl`). `head` = archetype drawn around the light, turning with the beam; `alarm` = value of the piece, not 0 -> `alarm_color`, pulsing. Game: green on SM_Base_Antenna, red while a living soldier is at alert 2 or 3 (`antenna.lua`); lantern `SM_Base_Beacon_Head` from `tools/models/beacon_head.py`. On a piece (`archetype`) it is one of `lamps_on`: lights with shadows and counts in `light_at` at night, so it exposes the player (beam lands 20-55 m away, 0.5 s every 10 s). Siren `alarm` from it while red. Not tied to power, cannot be shot out.
- Shadow map 4096 (`SHADOW_SIZE`), each lamp 1024; 36 reads for the sun, 16 per lamp.
- Top floor: railing `ROUND` (command_look.py) around body + walkway + left wing roof. Pillars `block_tex_pillar`. Tower panes bulletproof.
- Tall grass: `archetype{ bush = true }` (`simulation/bush.*`), game piece `block_grass_tall`: box of any size, no contact, rays pass (physics layer AIRY; editor mouse finds it), sight lost after 1 m of it; `game.tall_grass`. 1.1 m hides who crouches (player value `hidden`, eye on screen shut). Standing or from above: seen. Six on vitrine (group "Mato alto").
- Grass to LIE in: owner 19/12: future. No prone stance, no prone clips in inbox; stance = stature ~0.25, speed, camera, aim, low grass 0.5 m hides.
- Orange dots on walls (any building) = `pow(0, 0)` in the sun's shine where _R = 1 (NaN -> min() -> brightest). Fixed in lighting.glsl; two earlier guesses (relief, lamp shine) were wrong. Shade is asked with the flat normal (`flat_way`). Pieces drawn without shadow get puddles (not in the rain map).
- Not measured: cost on a mid-price PC.
Open: entrance (block portico heavy; pictures: slim canopy, raised base, steps); ceiling lights/screens glow but cast no light (rusty lamps do); lit windows at night; clouds with volume ("not now"); puddle and grass brush; wind. Then step 2 of `geracao-de-terreno.md`.
Uncommitted on purpose: ProjetoFOB `game/tuning.lua`, `game/recordings/`; here `prototipos/p5-world/game/*`.

Note: commits 1eee17d here and 68d9314 in ProjetoFOB (19/12/2026) carry an old message by mistake; their content = this section (textured blocks, rail, grass, glass, Command look, pane crossing, stair ramps).
