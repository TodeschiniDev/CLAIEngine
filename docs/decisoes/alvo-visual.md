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

## Progress (18/12/2026)
- Done: HDR + tone shoulder + bloom; soft sun shadows; SSAO; gradient sky, sun/moon disk, twilight band, clouds, far mountains painted on the sky (far_hills); haze tinted by sun; concrete grain on blocks; wet ground + puddles mirroring (screen space); night-lit blocks (archetype lit/lit_glow: light strip). All environment{} knobs, number or tunable (group Luz).
- Judge: map `vitrine` (Command facing the sun, props, lamps) + `python tools/look_compare.py` (game vs reference, day/dusk).
- Open: windows (glass = solid piece: blocks sight/vaulting, owner decides; or draw-only pieces, engine work); indoor light (12 shadowed lamps max); facade detail = modeler; color grading.
- Owner 18/12/2026 (vitrine): likes wet ground/puddles, sky; puddles everywhere (indoors, on tables) = wrong, plan first; self-reflection of player odd; clouds look like blurred smears at times, want volume; models + textures needed to compare (modeler).
- Puddle proposal (awaiting owner): auto = rain map from above (shadow-map-like, roofed = dry) + outdoor ground only (terrain/road/yard, not on pieces) + low spots + no slopes; later editor brush (add/remove, wet areas). SSR miss fallback: local dark, not bright sky.
- Owner 18/12/2026 decided: puddles auto (done v0.9.125: rain square in shadow map, pieces from above = roof; ground square = low spots; brush later). Glass: decorative, sight passes, blocks bodies, shot breaks it, bulletproof kind stops shots (done: Archetype glass 1/2, drawn in ghost pass, sight skips glass bodies; game: block_glass, combat.lua). Melee/dive through panes: not yet (kit windows only).
