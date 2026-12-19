# Player character (owner's proposal, 19/12/2026)

Before the buildings' looks (owner). Source: `inbox/proposta-de-personagem/`: 9 drawn sheets (1344 x 756, hero + ortho views + callouts) + `riggin e outros.txt` (25-34k tris, 4 UV sets, rigid plates on one bone, pivots at hand/socket).
Sheets: armored balaclava (skull on the back, temple LED), spine backpack (antennas, cyan LEDs, dock), fiber-optic camera/drone module (arm), wrist computer (hinged radar screen), suppressed pistol + thigh holster, knife + back sheath, grappling hook + winch, hacking spike + pouch, smoke/EMP grenades. Palette: polymer #3A3F45, metal #5A626A, olive webbing, cyan glow.
**Body: `Personagem-referencia.jpg`** (arrived 19/12/2026; front, 3/4, side, back): black fitted combat shirt and trousers with folds, olive webbing bands, fingerless gloves, boots; plates on shoulder (2 pieces), forearm, elbow, knee, shin; half mask + helmet + ear cups, only the eyes bare; diagonal chest rig (3 magazines, radio, 2 canisters), belt (pouches, hook, knife behind), thigh holster + pouch. Plates and webbing cover most joints: the cloth body under them can be simple.
**No lights anywhere on him (owner, 19/12/2026): nothing that calls attention.** Drops every cyan LED and lit screen of the sheets, and the "LEDs show state" idea below.

## Done (19/12/2026)
- `wear = { { piece = "gear_backpack", bone = "Spine2" }, ... }` in `archetype{}`: rigid pieces (other archetypes, so relief/shine/several materials) on any bone of the skin. Modelled on the character standing in its own file: no offsets; new body = run the script again. Reverse: Low.
- Characters take `_N`/`_R` beside their `texture` (`relief.glsl`, shared with the scene).
- Backpack `tools/models/gear_backpack.py` (2388 tris; straps laid on the body by rays), `tools/textures/gear_textures.py` (polymer, metal, rubber, webbing: use for all gear). Antennas stand up 10 cm over the pack: may go through a window's top in the dive (not measured).
- Head `tools/models/gear_head.py`: `gear_helmet` (3756 tris, bone Head; helmet + half mask + ear cups, worn skull behind) and `gear_collar` (360, bone Neck: apart so it does not cut the shoulders when the head turns). Only the eyes open: shows the body's own face (blue puppet now, the new body's later). Shared materials `gear_mats.py`; cloth `T_Gear_Cloth` is meant for the clothes too.
- **Head v1 rejected (owner, 19/12/2026: "muito longe da referencia")**: eyeballed proportions. Rule since (owner: "sempre assim"): skill `modelar-por-referencia`, tool `tools/models/sheet.py`. Backpack v2 made with it (19/12/2026: 6936 tris + waist belt 1036), NOT in the game: waits for his yes; files in `inbox/sheets/backpack/assets/gear` (needs new textures T_Gear_Edge, T_Gear_Grille; webbing less yellow). 2.5 cm higher on the back (full-body sheet). On install re-check cover, dive, antennas against the head.
- Head v2 (same files, rewritten; 4020 + 864 tris), in the game since 19/12/2026 for him to judge. Textures `cowl_textures.py`: seams, folds, skull and eyes projected from his drawing; skull at full size (his ask). Copy in `inbox/proposta-de-personagem/balaclava-v2`.
- `wear` item `hides = true`: the body's skin on that bone and those after it shrinks into the joint (the Y Bot's head is deeper than the cowl).
- Known gaps against the sheet: folds too wavy (drawn: diagonal creases), no clip between jaw bar and chin, collar's front stands off the Y Bot's low chest.
- Cover: 40 cm from the wall, pack 25 cm deep: fits. Deeper gear on the back needs GAP in `cover.lua`.

Analysis (Claude; nothing decided, nothing made):
- Doable headless in Blender (as the base pieces): all hard gear. Weak: organic parts (face/eyes, folded cloth, body). Body from a generator (Tripo, as `SK_Player.fbx`) or bought/free base, on the Mixamo skeleton so all clips still work.
- (done) Engine lacked: pieces fixed to any bone (only `hold`, one item in the hands); relief/roughness/glow on skinned characters (`skinned.frag` = color only). Both small/medium, needed first.
- In the game today: knockout from behind (no knife), thrown stone, rifle. Pistol, hook, hacking, smoke/EMP, drone camera, wrist radar = new mechanics, one at a time; gear can be worn as looks before it works.
- Suggested order: engine (bones + relief + glow) -> backpack on the Y Bot as proof -> balaclava -> body -> rest of the gear; mechanics: suppressed pistol first.
