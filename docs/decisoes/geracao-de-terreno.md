# Terrain generation track (owner, 18/12/2026)

New track beside the first gameflow (`plano-bases.md`, kept: owner's list `next_steps.txt`, group "## Primeiro gameflow"; step 3 "three bases" may run alongside). Owner's list group "## Geração de terreno".

## Workflow (owner)
1. Owner makes a map with a parameter generator (classic game map tools); then sculpts by hand as today.
2. Map saves itself; snapshots when he wants (map versions, exist: `versions.cpp`).
3. He develops terrain + a base together. At the end he publishes the map either for players to build their base on (terrain locked), or with its base as a game-owned invasion base.
4. Saving maps/bases is hard to grasp: UI must make it plain.
5. Graphics quality toward his reference pictures (below).

## Decided (owner 18/12/2026)
- **Visual target, first milestone (owner, later same day):** the four Command pictures (`alvo-visual.md`), not the canyon pictures. Canyon pictures = later target, only if he wants more after reaching the Command look ("if I like this fidelity we stop there"). Why: look comes mostly from light (engine work), fewer assets, fits a mid PC; nothing is lost going on.
- **Order:** 1 light and look toward the Command pictures (ranked list in `alvo-visual.md`: exposure/tone + glow, soft shadows + AO, colored fog + sun shafts, indoor light, reflections on puddles/glass, ground/grass/trees as in the pictures) -> 2 generator -> 3 "Meus mapas" + publish. Rich terrain (rock strata, erosion detail, scatter as the canyon pictures) = later. Was: terrain look first, light alongside.
- **Player never changes terrain:** no flatten, no sculpt; player roads change nothing (painted / pieces on the ground). Owner as developer: roads that cut terrain, as today. Closes COBERTURA "Player ground work on a lot".
- **Build zones:** the map's author marks lot areas and which buildings (and levels) go in each, e.g. "Comando level 1-3 + others here". Part of step 3.
- **Target machine:** mid-price PC (replaces Steam Deck 30 fps in `alvo-visual.md`). Measure costs on a mid GPU, not the owner's RTX 4080.
- **Assets:** free (texture sites, CC0), bought, or AI-made (e.g. Tripo). Licenses in `docs/LICENCAS.md` as usual.
- Reverses "gameplay before visuals" (10/12/2026) for this track only.

## References (owner's pictures, 18/12/2026; in the chat, not yet in the repo: ask him to drop them in `inbox/`)
Dry canyon military base: layered red rock cliffs (strata), dirt roads, sparse pines, bushes; night: many street lamps, warm pools, searchlight beams (towers, helicopter), stars, haze; dusk: warm fog, distant mountain layers. Detailed props: trucks, quonset huts, sandbags, barrels, radar tower.

## Plan per step (Claude's proposal, sizes; step 1 now = light/look toward the Command pictures, see Decided; the canyon-level terrain look below = later)
1. **Terrain look, canyon level (grande, later):** materials by slope/height (triplanar rock on steep, strata bands on canyon walls, dirt, sand, road dirt), scattered grass/bushes/rocks (instanced), longer view distance with LOD for 1.1 km maps. Test on `canyon`. Heightfield limit: no caves/overhangs; vertical walls need rock meshes on steep slopes (assets).
2. **Generator (grande):** in-editor panel: size, seed, relief type (canyon/plateau/hills/valley), height, roughness, erosion, rock layers, rivers, vegetation, lot place/size; preview; Generate -> map.lua + terrain/ tiles (as `ProjetoFOB/tools/make_wild.py` does today). Techniques: fBm + ridged noise, domain warp, hydraulic/thermal erosion, terracing for strata, slope/height masks. Short research when starting. Must always leave a buildable lot and fair entries.
3. **Meus mapas + publish (medio):** one screen; per map: Terreno (+snapshots), Bases do jogo, Publicar. States: in development / for players to build / invasion base. Publish = frozen copy (players' bases depend on its terrain; changes = new version). Player bases saved in the player's save, not game/maps. Build zones. Plain names: Mapa, Base, Foto do mapa; "Salvo automaticamente às hh:mm".
4. **Light and effects (grande):** many shadowed lamps at night, light shafts/beams, colored fog, dusk, HDR/bloom/AO (`alvo-visual.md` list).
