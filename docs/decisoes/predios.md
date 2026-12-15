# Buildings, interiors, light

Owner talk 09/12/2026. Plan, not implemented; enters by slice stages (`fatia-1.md`).

## Owner decisions
- **Buildings by generator over a modular kit** (as in Unity) with richer architecture: curved walls, rounded corners, towers, 45°, setbacks, bay windows, arches. Current kit made by Claude in Studio; can be redone. Med.
- **Decals** (dirt, stains, cracks, signs) matter. Med.
- **Smaller world, many interiors** rather than big facade-only. High.
- **Baked light** + **continuous day/night**. High.
- **Tool, not procedural:** generator runs once in the editor, result saved, owner finishes by hand. Match generates nothing; only items and enemies vary. Low.
- **Engine for one person and teams:** nothing new may assume a single author. Med.

## Buildings
- Owner draws the footprint: straight and curved runs (radius 2/4/6 m, ends on 2 m grid); picks style, floors, seed; generator places pieces (shop ground floor, varied windows/balconies, top setback, roof clutter), per-building color and dirt.
- Output = plain pieces, editable one by one. Building keeps choices (style, seed); "regenerate" redoes only what the owner didn't touch.
- Curved piece: collision slices the curve into boxes.
- Kit spec for Studio before any code: piece list, sizes, corner pivot, style variants.

## Interiors
Pick **who lives there and what happened** first; interior follows (coherent, tells a story). Starting table, owner may change:
- Use: home, shop, bar, pharmacy, office, clinic, storage. Income: poor/middle/rich. Era: old/70s/modern.
- Dweller: alone, couple, family with kids, elderly, students. Interests: musician, reader, mechanic, artist, gamer. Habit: tidy/normal/messy/hoarder.
- Event: lived in, fled in a hurry, looted, makeshift shelter, attack, abandoned.

Layers: plan (rooms by use/income) → main furniture (common sense: bed on wall, sofa facing TV, door clear) → secondary → clutter (by habit) → 1–3 story objects → event layer (mess, damage, loot, decals, dead bulbs).

Against repetition: tagged assets (income, state, style); neighbors avoid same model and layout; recolor/rematerial; rarities. **Measured:** a tool generates 100 interiors and reports repetition in text.

Game link: items by dweller (doctor → medicine); shelters and cover for enemies.

## Drawing and performance
- Hide unseen: outside, no interiors drawn; inside, the room + neighbors through doors (rooms and portals).
- Interior streamed near its door, gradually.
- Many pieces per street: batch drawing; measure on Steam Deck.

## Layered light (continuous cycle)
- Sun + shadows: live (exists). Sky light: stored sky visibility per point × hour's sky color.
- Bounced sun: baked for ~6 hours, blended by clock. Lamps: own layer, on at night (dead in abandoned). Player torch: live.
- Engine generates pieces' second UV set (lightmaps); Studio workflow unchanged.

## Team
- Content in files per area or building (not one `placed.lua`): no git fights.
- Baked light and big generated files: out of git, built by a machine or at packaging.
- Editor guide for people (today docs are for Claude).
