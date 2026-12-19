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

## Progress (18/12/2026; latest state = "Handoff" at the end)
- Done: HDR + tone shoulder + bloom; soft sun shadows; SSAO; gradient sky, sun/moon disk, twilight band, clouds, far mountains painted on the sky (far_hills); haze tinted by sun; concrete grain on blocks; wet ground + puddles mirroring (screen space); night-lit blocks (archetype lit/lit_glow: light strip). All environment{} knobs, number or tunable (group Luz).
- Judge: map `vitrine` (Command facing the sun, props, lamps) + `python tools/look_compare.py` (game vs reference, day/dusk).
- Open: windows (glass = solid piece: blocks sight/vaulting, owner decides; or draw-only pieces, engine work); indoor light (12 shadowed lamps max); facade detail = modeler; color grading.
- Owner 18/12/2026 (vitrine): likes wet ground/puddles, sky; puddles everywhere (indoors, on tables) = wrong, plan first; self-reflection of player odd; clouds look like blurred smears at times, want volume; models + textures needed to compare (modeler).
- Puddle proposal (awaiting owner): auto = rain map from above (shadow-map-like, roofed = dry) + outdoor ground only (terrain/road/yard, not on pieces) + low spots + no slopes; later editor brush (add/remove, wet areas). SSR miss fallback: local dark, not bright sky.
- Owner 18/12/2026 decided: puddles auto (done v0.9.125: rain square in shadow map, pieces from above = roof; ground square = low spots; brush later). Glass: decorative, sight passes, blocks bodies, shot breaks it, bulletproof kind stops shots (done: Archetype glass 1/2, drawn in ghost pass, sight skips glass bodies; game: block_glass, combat.lua). Melee/dive through panes: not yet (kit windows only).

## Handoff (18/12/2026, end of day; chat moved to another account, same PC)
State: engine 9ded471 pinned in ProjetoFOB (a299e24), CI green; engine tests 252 ok, game 97 ok. Last tag v0.9.128 (ece9d76); later commits = layout tool and docs only.
- Glass (v0.9.125-127): own pass `Pass::glass`, sky reflection + Fresnel so it reads as a window (owner: "could not see it until I shot"). Kit pieces named `_Glass` = glass, `Bulletproof` = kind 2. Aim line passes a pane without breaking it.
- Model materials `Light...` / `Screen...` glow (v0.9.128, `ModelCache::shine`). GLOW ONLY: they light nothing around. Real lamps exist only for SM_Base_Wall_Light and SM_Base_Door_Canopy (ProjetoFOB game/level.lua); ceiling lights, desks, tower LED cast no light. No automated test of the glow.
- Command rebuilt from REQ-10 + REQ-11 kits as in the pictures: vitrine, group "Comando kit", 564 pieces, center x 44, ground 20, z 0. Made by `python tools/models/command_layout.py ../ProjetoFOB/game/maps/vitrine/placed.lua 44 20 0`: REPLACES the whole group, so if the owner edits those pieces, don't rerun it.
- Seen in photos: outside day and dusk only. NOT verified: the hall (photos did not frame it), both floors inside, stairs, steps, tower door, outside stairs, ceiling lights, screens. Owner has not answered about it yet.
- Owner 18/12/2026: rebuild the Command only with every piece at hand (done so). Clouds with volume: wanted, "not now".
- Owner's last map edit: raised the whole group "Luzes" 2.5 m. Brings the old Command's LED strip back to y 31.68 (right), but the 7 street/base lamps went with it: base y 22.25-22.55 over ground 20, likely floating. Committed as he left it; ask before changing (right for lamps: 20.05 / 19.75).
Open, in no decided order: check the Command inside and fix what blocks; light cast by the ceiling lights / indoor light; lit windows at night; melee break and dive through the new panes; clouds with volume; puddle brush. Then step 2 of `geracao-de-terreno.md` (generator).
Uncommitted on purpose: ProjetoFOB `game/tuning.lua` (owner's HOUR) and `game/recordings/` (his recordings); here `prototipos/p5-world/game/*` (old untracked output, not from this work).
