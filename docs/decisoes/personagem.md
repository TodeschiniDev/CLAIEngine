# Player character (owner's proposal, 19/12/2026)

Before the buildings' looks (owner). Source: `inbox/proposta-de-personagem/`: 9 drawn sheets (1344 x 756, hero + ortho views + callouts) + `riggin e outros.txt` (25-34k tris, 4 UV sets, rigid plates on one bone, pivots at hand/socket).
Sheets: armored balaclava (skull on the back, temple LED), spine backpack (antennas, cyan LEDs, dock), fiber-optic camera/drone module (arm), wrist computer (hinged radar screen), suppressed pistol + thigh holster, knife + back sheath, grappling hook + winch, hacking spike + pouch, smoke/EMP grenades. Palette: polymer #3A3F45, metal #5A626A, olive webbing, cyan glow.
**Missing: the body** (shirt, trousers, boots, gloves, vest, shoulder/knee plates): text only, no picture, no full figure.

Analysis (Claude; nothing decided, nothing made):
- Doable headless in Blender (as the base pieces): all hard gear. Weak: organic parts (face/eyes, folded cloth, body). Body from a generator (Tripo, as `SK_Player.fbx`) or bought/free base, on the Mixamo skeleton so all clips still work.
- Engine lacks: pieces fixed to any bone (only `hold`, one item in the hands); relief/roughness/glow on skinned characters (`skinned.frag` = color only). Both small/medium, needed first.
- In the game today: knockout from behind (no knife), thrown stone, rifle. Pistol, hook, hacking, smoke/EMP, drone camera, wrist radar = new mechanics, one at a time; gear can be worn as looks before it works.
- Cyan LEDs on the back vs stealth: idea, LEDs show state (hidden / seen) instead of the HUD eye. Owner's call.
- Suggested order: engine (bones + relief + glow) -> backpack on the Y Bot as proof -> balaclava -> body -> rest of the gear; mechanics: suppressed pistol first.
