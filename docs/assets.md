# Owner asset records

Files out of git (`inbox/` and games' `assets/`). Unclear origin: ask owner for license.

## Character and weapons (from owner's Unity project, 08/12/2026)
| File (in `inbox/`) | What | Origin / license |
|---|---|---|
| `Models/Player/SK_Player.fbx` | player, own skeleton (Unity names: Hips, Chest, Left_UpperArm...), Unity import scale 1.604. **The usable one**: mesh/UVs match `T_Player_Albedo.jpg`; Mixamo clips retargeted by bone role (`retarget.cpp`); engine scales to capsule | owner's Tripo (paid plan, auto-rig, 05/11/2026): commercial rights his. Check Tripo terms before release |
| `Models/Player/Y Bot.fbx` | Mixamo test dummy: Mixamo skeleton (clips fit as is), 1.80 m, T pose, two meshes, material colors only. **p5 player since 08/12/2026** (owner: better for testing than Tripo's possibly faulty rig). p5 `assets/player/ybot.fbx` | Mixamo (Adobe): game use OK, no redistribution |
| `Animations/Player/SK_MixamoPoseReference.fbx` | Mixamo reference pose | Mixamo |
| `Models/Player/Textures/T_Player_Albedo.jpg`, `_Normal.jpg`, `_MetallicSmoothness.png` | player textures (Unity format: smoothness in alpha) | with the model |
| `Models/Weapons/<Pistol, Rifle, Shotgun, Sniper>/SM_Weapon_*.fbx` | unrigged guns, scale 1; colors from palette (FBX asks `T_Props_Palette.png`; owner brought `Models/Weapons/T_Weapons_Palette.png`, 128×128, used instead) | made by Claude in Blender for owner's MEZ project (03/11/2026): owner's |
- Deleted at owner's request: `SK_PlayerInHouseRig.fbx` (another low-poly palette dummy, wrong colors with player texture), Unity `.meta` files (scale, loop, frames read first).

Animations (skeleton "mixamorig:", 30 fps; Mixamo or paid Unity Asset Store, reloads made in MEZ; game use OK, no redistribution; hip height kept, forward motion dropped — physics moves):

| Clip | Frames | Loop | | Clip | Frames | Loop |
|---|---|---|---|---|---|---|
| Idle | 0-231 | yes | | Shoot | 0-35 | no |
| Walk | 0-33 | yes | | Raise | 0-26 | no |
| Run | 0-20 | yes | | Reload | 0-99 | no |
| AimWalk | 0-41 | yes | | Reload_Pistol | 0-48 | no |
| StrafeLeft | 0-31 | yes | | Reload_Rifle | 0-75 | no |
| StrafeRight | 0-43 | yes | | Reload_Shotgun | 0-90 | no |
| Jump | 0-18 | no | | Reload_Sniper | 0-99 | no |
| Die | 0-132 | no | | | | |

Packs in inbox (08/12/2026):
- `Animations/Pro Rifle Pack`: 49 Mixamo rifle clips (idle, walk/run/fire in 8 directions, crouch, 3-part jump, turn, deaths). p5 `assets/player/rifle/` (names with `_`).
- `Animations/Universal_Traversal_Anims`: **paid** Unity Asset Store pack (climb, vault...), Unreal skeleton (pelvis, spine_01, upperarm_l...). FBX, PDF, 8 `.mat` kept; Unity files deleted (owner). Game use OK, no redistribution. Needs Unreal names in `humanoid.cpp` (`travessia.md`).

License sources: MEZ `MODEL_LICENSES.md` (08/12/2026) and owner answers.

## Only what is used stays in the game (owner, 15/12/2026)
ProjetoFOB `assets/` holds only models in use; 260 FBX out (257 city -> 12). Need one: copy it from the Studio library, `inbox/REQ-NN/` or the backup, with its textures (names inside the FBX).

## Studio library (`CasaDoPaoDeQueijoAssets/dados/biblioteca`, 09/12/2026)
Read only: copy into the game's `assets/`, never touch Studio. 277 items, ~270 MB, FBX with loose JPG/PNG (`_Albedo`, `_Normal`), each with `item.json` (size, bones), many with `README.txt` (fitting).
- **"MEZ City Kit"** (`SM_*`): exterior/interior walls (door, window, shopfront), corners, floors, roofs, stairs, sidewalks, streets, rails; 2 m grid, 3 m floor, 90° turns; pivot at piece corner (door: hinge). Interiors, furniture, items (key, card, medkit, ammo), 15 prop cars.
- Characters (`SK_*`): 6 zombies + 1 survivor, 67 bones, Tripo (1 m tall in file).
- 22 animations (shoot, reload, aim, die, zombie scream), 4 sounds.
- Origin (owner): his own, Mixamo, paid Tripo. Mixamo: game use OK, no loose redistribution. Tripo paid = commercial use per owner; when shipping, check that plan's terms and keep proof.
