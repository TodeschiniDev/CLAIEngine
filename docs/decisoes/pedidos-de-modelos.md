# 3D model requests (REQ)

Owner 10/12/2026: precise models and textures (building pieces, road surfaces, street props) come from a separate chat, the **modeler**. Downloads still enter via `inbox/` (`mundo-aberto.md`). Low (text only).

- Shared folder `docs/pedidos/` (owner): modeler checks for new requests there. Its `LEIAME.md` is for the modeler: flow, engine rules (sizes, names, pivot, formats), request template.
- States in each REQ: open → in progress (or question) → delivered → accepted or redo. Modeler writes only Questions, Delivery and the State line; Claude the rest. Delivery in `inbox/REQ-NN/` (out of git).
- Check: Claude measures (names, sizes, pivot, 3×3 tiling seams, triangles) and sees it in game before accepting; only then copies to game assets.
- Format made from scratch for this engine (owner: don't copy the other project's).
- **Art direction (owner with modeler, 10/12/2026): realistic**, to develop the engine well (light, materials, relief); stylized later on that base. Med. Style: modern realistic city; only CC0 photo textures, origin in Delivery, originals in `inbox/REQ-NN/fonte/`. Prototype art, fast and swappable (gameplay first).
- Reverse requests `ENG-NN.md`: modeler asks the engine, Claude decides and answers there. ENG-01: **showcase** (`engine/tools/vitrine.cpp`, v0.9.27): windowless photos of road textures or a model with text numbers.
- **REQ-01 road surfaces**, accepted 10/12/2026 (ambientCG CC0 + `_N`). In game since v0.9.25 (`road_look.cpp`), images in game `assets/roads/` (out of git; without = old color). World-meter tiling: asphalt and dirt every 4 m along the road (junctions on world grid), **paver** sidewalk every 2 m on the world grid (joints would skew on diagonal roads), curb every 1 m. Missing: two-asphalt blend, painted lines (need transparency).
- **REQ-02 street props** (lamp post, traffic light, blank signs, bin, bench, hydrant, bollard, drain, bus shelter), opened 10/12/2026.
- **REQ-05..08** opened 16/12/2026 (owner: nice blockout for the bases, not final art): walls/gate/tower, prefab building kit (level 2 look; the other looks = same sizes, other prefix), what is inside and on each building, valley and yard. Claude assembles the buildings from the kit.
- **REQ-05..08 accepted 16/12/2026 (`v0.9.89`)**, 89 pieces in `ProjetoFOB/assets/{base,prefab,nature}` (all of them: the owner places them; exception to "only used models"). Kits `base`, `prefab`, `nature`. Collision files made in one go by `vitrine colisao <game> <kit>`; by hand: GuardPost, Tower, Mine_Frame, Tent (auto filled the inside), pines (trunk only).
- `trade { from, to, lift, drop }` in the level + button in Objetos: the owner changes an old map's blocks for models himself (one undo). Never done to his map by me.
- Next: the six buildings as `building{}` from the prefab kit with REQ-07 inside.
- Later: Glass material for windows (owner deferred glass transparency, 15/12/2026).
