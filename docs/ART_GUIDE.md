# Art guide for CLAIEngine and ProjetoFOB

For an AI (or person) who will make the art: models, textures, characters, animations, HUD images. It assumes no knowledge of the project. State of 16/12/2026, engine `v0.9.86`; checked against the code. Where this and the code disagree, the code wins: ask.

What the game is and what each building and piece is for (levels, sizes, gameplay meaning): [`DESIGN_GUIDE.md`](DESIGN_GUIDE.md).

Talk to the owner (Rodrigo) in Brazilian Portuguese, simple words; he is not a programmer. File and object names in English.

## 1. The project in short
- **CLAIEngine**: own 3D engine (C++20, Vulkan through SDL3 GPU, Jolt physics, game rules in Lua). Not Unity, Unreal or Godot: no prefabs, `.meta`, materials or shader graphs. Art enters as plain files: FBX + PNG/JPG.
- **ProjetoFOB** (working name): third-person, single-player stealth game. The player infiltrates military bases built by players, reference MGSV forward bases. Cold valley, few pines, a region with a rare ore, groups spying on each other.
- **Targets**: Windows, Linux, Steam Deck. Never under 30 fps on Steam Deck.
- **Phase**: gameplay first. Most buildings are still plain colored blocks. Art now is for testing the engine: fast to make, easy to swap. Do not polish one piece for days.
- **Style** (owner): realistic, modern. May be stylized later on that base. No fine grain that flickers from afar.
- The simulation never reads the art. A missing file does not break the game: a colored block or capsule stands in. So every piece can be replaced at any time **under the same file name**.

## 2. The rules that matter most
1. 1 unit = 1 meter. Y up, right-handed. Reference person: 1.80 m tall, 0.60 m wide.
2. **FBX** for models, characters and clips. **PNG or JPG** for images. Textures are separate files **beside the FBX** (or in a `Textures` folder there). Embedded textures are not read.
3. Base at y = 0. Pivot: see section 4.
4. Opaque surfaces only. Alpha is ignored.
5. Maps used: color, normal (OpenGL, green up), roughness (red channel). Nothing else.
6. Apply transforms before exporting. Delete spare UV sets: only the first is read.
7. No collision meshes, lights, cameras or LODs in the file. Every mesh in the file is drawn, a `UCX_` one too.
8. Only art with a clear license (section 11).

## 3. What the engine draws today

| Works | Does not exist yet |
|---|---|
| Color, normal, roughness on still models | Transparency, alpha cutout, real glass |
| One flat color per material, no texture | Metal map, AO map, emissive/glow |
| Several materials per still model | Normal and roughness **on characters** |
| Sun or moon with shadows; up to 12 lamps with shadows at once | Baked light, lightmaps, reflections |
| Sky light by direction, distance fog, day and night | Decals (planned), LODs |
| Mipmaps, 8x anisotropic filtering, repeating textures | Vertex colors from FBX, morph targets/blend shapes |
| Skinned characters, clips from other humanoid rigs | Cloth, hair cards, foot IK |

Work around it, do not deliver files that depend on the right column. Extra maps (`_AO`, `_M`) are welcome as files, kept for later, not used.

- **Glass**: a solid panel, dark blue-gray.
- **Fences, grates, leaves**: real geometry, or painted on a solid face. No cutout cards.
- **Lit bulbs, screens, LEDs**: paint them light; they will not glow. Real light is added in the game's Lua (`lamp{}`): tell us where the bulb is, in meters from the pivot.
- **Both faces of each triangle are drawn** (no culling). Normals still matter for light: point them outward.

### Light model, to judge the look
Diffuse + sun highlight (Blinn-Phong with Fresnel) + a little sky at grazing angles. Not full PBR. No metal: paint the metal tone in the color map (mid gray, not black) and use low roughness. There is no tone mapping and no gamma conversion: **image values go to the screen times the light**. A flat material color is also read raw: in Blender, type the number you want to see on the screen as if it were sRGB 0–1. It will look lighter in Blender than in the engine.

## 4. Still models (buildings, props)
- **Axes**: after export, +X = right along the piece, +Y up. From Blender: `axis_forward="-Z"`, `axis_up="Y"`. Then Blender +Y becomes engine −Z and Blender −Y becomes engine +Z.
- **Front**:
  - Signs, traffic lights, street props: front looks to **−Z**; a bench has its back at +Z; lamp and traffic light arms go to +X.
  - City Kit exterior walls: the **outside looks to +Z** (Blender −Y), the piece runs from the pivot along +X.
  - Remaking a piece? Copy the axes and pivot of the one it replaces.
- **Pivot**:
  - Props: middle of the base, on the ground.
  - Posts with an arm: foot of the post.
  - Building pieces: on the corner, on the grid.
- **Building grid**: 2 m wide, 3 m per floor, 90° turns. Ends of neighboring pieces must meet exactly. Measured on pieces in use: wall 2.00 × 2.99 × 0.30 m; flat roof 2.00 × 2.00 × 0.12 m.
- **Openings**: the window is 1.0 m wide, from 0.9 to 2.2 m high (x 0.5 to 1.5 m along the piece). Character animations are fitted to this hole: keep it exactly. Doors: at least 1 m free width, or soldiers cannot find a path through.
- **Materials**: one draw per material, so few: 1 to 3 for a prop, up to 6 for a wall piece. Share textures between pieces.
- Negative scale and mirrored instances: apply before exporting and check the normals.
- `.glb` is read only for geometry and flat color (material or `COLOR_0`), **without textures**, and it does not appear in the editor's list of pieces. Use FBX.

### Collision: made by the engine
The editor turns each model into at most 16 boxes by looking at its shape in 5 cm cubes.
- Bits smaller than about 20 cm, thin trims and sills under 10 cm are left out.
- An opening must be a real hole in the mesh, or it will be solid.
- Curved and diagonal shapes become boxes: keep big structures straight or cut into straight pieces.
- A mesh that closes a doorway (for example a closed door leaf) closes it in the game. Send door leaves as their own file, pivot on the hinge.

### Names the game rules read
Files: `SM_<Kit>_<Piece>_<Variant>.fbx`. A piece is used as `<folder>/<file name>`, for example `city/SM_Wall_Ext_Concrete`. Renaming a file breaks maps that use it. Some words change the behavior:

| In the name | In the game |
|---|---|
| material `Light...` / `Screen...` | that part shines by itself: a lamp (more as it gets dark), a screen (always). Material names, not file names |
| `_Glass` | a window pane: drawn see-through, soldiers see through it, bodies do not pass; a shot breaks it. With `Bulletproof`: does not break, stops shots. Glass is always its own piece, never part of a wall |
| `Barrier` | the player vaults it. Any other piece 0.55 to 1.3 m high and up to 0.8 m deep is vaulted too, by its shape |
| `SM_Wall_Ext...` without Window, Door, Storefront, Dock, Corner | the player can climb it |
| `OpenWindow` | a hole without glass: climbed through |
| `Window` | has glass: can be broken and dived through |
| same name + `_Broken` | replaces the window when its glass breaks: same size, pivot and opening, no glass in the middle |

## 5. Textures
- **Names**: `T_<Subject>_<Name>.png`. Beside `X.png` the engine looks for `X_N.png` and `X_R.png`. Also accepted: `X_Albedo`, `X_BaseColor`, `X_Color` or `X_Diffuse` with `X_Normal` and `X_Roughness`.
- The FBX material must point to the color image (Base Color). The path is ignored: only the file name counts. Normal and roughness are found by name even when the material does not point to them.
- **Normal**: OpenGL, green up. From a DirectX source, invert green. No tangents needed.
- **Roughness**: red channel, black = smooth, white = rough. A glossiness or smoothness map must be inverted. No `_R` = no shine at all.
- **Size**: 1024 × 1024 is the standard, 512 for small props. Images stay **uncompressed** in video memory: 1024² is about 5.6 MB with mipmaps, 2048² about 22 MB, 4096² about 90 MB, for **each** map. Ask before going over 1024.
- **Tiling**: UVs may go past 0–1 (the image repeats). Seamless on all four sides. Keep real scale: say how many meters the image covers, usually 1 to 4 m. At 1 m per image a 1024 map gives about 10 pixels per cm: plenty.
- No text and no real brands, unless asked.
- **Palette** option: a small image of flat color squares, UVs on the middle of a square. Good for small items.

### Road textures (fixed names, `assets/roads/`)
`T_Road_Asphalt_A` and `T_Road_Dirt` cover 4 m; `T_Sidewalk_Blocks` 2 m; `T_Curb` 1 m along. Each with `_N` and `_R`, PNG only. The engine makes the geometry of roads, sidewalks and curbs. `T_Road_Asphalt_B`, `T_Road_Lines` and `T_Sidewalk_Concrete` exist but are not drawn yet.

### Made by the engine, do not model
Terrain (flat color by rules, no ground textures yet), roads, sea, sky. Walls and fences drawn in the editor are blocks today; models will replace them: REQ-05 has the sizes (one piece every 2 m).

## 6. Characters
- One FBX with skinned meshes and one skeleton. Several skinned meshes are fine; meshes without skin are ignored.
- T pose or A pose, standing, feet at y = 0, **facing +Z** (from Blender: facing −Y).
- **Humanoid skeleton** with one of these naming styles: Mixamo (`mixamorig:LeftForeArm`), Unity (`Left_LowerArm`) or Unreal mannequin (`lowerarm_l`). Mixamo is the simplest: the clips in use fit without adapting.
- **Keep the hand bones `RightHand` and `LeftHand`** (that spelling, after the prefix): the gun is attached to them. Other names need a change in `level.lua`: say so.
- Up to **4 bones per vertex** (only the 4 strongest count).
- **One texture for the whole character**: a single UV layout in 0–1 for all its meshes and one color image. The image linked inside the FBX is **ignored** here; the game points to it in Lua (`texture = "player/x.png"`). Without it, only flat material colors are shown (a material with an image comes out white). No normal or roughness: paint the volume into the color, softly.
- Height: the engine scales the model to the body in the game (1.80 m). Keep normal proportions, or hands and feet miss walls, windows and covers.
- Nothing that hangs or stretches far from the body: no cloth physics, and capes go through walls.
- Soldiers are read at night and from afar: clear silhouette, uniform different from the player's. Two factions are planned, same shape, different colors.
- In use now: player = Mixamo Y Bot (55,000 triangles, for testing); soldiers = the same, painted olive. **A real player and a real soldier are the biggest art gap.**

## 7. Animations
- One FBX per clip: the **first** animation in the file is the one used. 30 fps. Mesh not needed.
- Same skeleton as the character, or any humanoid with the names above (adapted by bone role).
- Walks and runs: forward motion in the file is welcome. The engine measures the speed from it, then removes it: physics moves the body. It picks the clip whose own speed is nearest to the body's.
- Cycles must loop cleanly: last pose = first pose.
- The body faces +Z at the start. Sideways and backward walks keep facing +Z.
- Crossing clips (vault, window, climb): keep the real path of the hips in the file. The engine's Claude measures it and tunes the body to it; a new clip means tuning again, so announce it.
- Clips in use: idle, walk, run, sprint, jump; the same with rifle plus eight walking directions; crouched, also in eight directions; aim, reload, deaths, vault, window, dive, climb.

## 8. Guns and things held in the hand
- FBX, real size, no skeleton. Barrel along **+Z**, top +Y, **pivot at the grip** (where the right hand closes). The muzzle is taken from the front end of the mesh.
- Color from one small palette image (one color per vertex, sampled at its UV), so no detailed texture on guns yet.
- Rifle in use: 636 triangles, 0.97 m long. Tell where the left hand holds, in meters from the pivot (now 0, 0.03, 0.35).

## 9. HUD images
PNG **with** transparency (the only place where alpha works). Draw them white: the game tints them. Now: `assets/hud/eye_0.png` (hidden), `eye_1.png`, `eye_2.png` (seen), 128 × 128, placeholders that may be replaced under the same names. Must read at small size over light and dark backgrounds. The editor's own icons come from a font (Lucide): not art work.

## 10. Triangle budget
There are no LODs: what you send is drawn at every distance, and again in the shadow of each lamp near it. The weak machine was **not measured with final art yet**, so these are starting numbers, to be adjusted:

| Piece | Triangles |
|---|---|
| Wall, floor, roof piece | 10 to 300 |
| Small prop | 100 to 800 |
| Large prop, street lamp, bus stop | up to 2,000 to 4,000 |
| Gun | up to 3,000 |
| Soldier | up to 10,000 |
| Player | up to 20,000 |

The request gives the limit for each piece. In doubt, fewer.

## 11. License
- The game will be sold. Photos and downloaded textures: **CC0 only** (ambientCG, Poly Haven). No CC-BY, no "free for personal use", nothing taken from other games.
- Record the source of every downloaded or generated asset: link, author, license, tool and plan (for AI generators, whether the plan allows commercial use).
- Mixamo and paid packs (Unity Asset Store) can be in the game but not be passed on as loose files.
- The engine repository is **public**: never put art files in git, nor secrets or personal data. Programs that generate art may go in `tools/`.

## 12. How to deliver
1. Requests are in `docs/pedidos/REQ-NN.md` (in Portuguese). `LEIAME.md` there has the flow; take the ones marked `aberto`. No request for what you want to make? Propose it to the owner first.
2. Deliver in `inbox/REQ-NN/`: the final files; sources (.blend, originals, scripts) in `inbox/REQ-NN/fonte/`. `inbox/` is outside git.
3. Check it yourself, from the project folder. No window opens and the owner's game is not touched:
```
engine\build\Release\vitrine.exe modelo inbox\REQ-NN\SM_X.fbx
engine\build\Release\vitrine.exe ruas inbox\REQ-NN
engine\build\Release\asset_info.exe inbox\REQ-NN\SM_X.fbx
```
   - `vitrine` (showcase) makes photos in `vitrine\` beside the file (front seen from −Z, side, three quarters, against the sun, 50 m), with a 2 m grid and a 1.8 m capsule, and prints triangles, size, pivot and the maps it found. Still models and road textures only.
   - `asset_info` describes any FBX in text: size, bones, materials, animations. Use it for characters and clips.
4. Fill in **Entrega** in the REQ: what was made, size and triangles of each piece, what differs from the request and why, origin and license. Change the state to `entregue`.
5. The engine's Claude measures it, sees it in the game, accepts or asks for changes, and copies it to the game. **Do not write in `ProjetoFOB/` nor in `engine/`.** Need something from the engine? Write `docs/pedidos/ENG-NN.md`.

No access to this computer? Send a zip with the same folders and the same text; the owner puts it in `inbox/`.

### Final check
- [ ] Opens in `vitrine` or `asset_info` with no error and no missing texture
- [ ] Size in meters right, base at y = 0, pivot and front as in section 4
- [ ] One UV set, transforms applied, normals outward
- [ ] Color, `_N`, `_R` beside the FBX, names matching, 1024 or less
- [ ] Nothing depends on transparency, glow or metal maps
- [ ] Triangles and materials within the limit
- [ ] Nothing flickers in the 50 m photo
- [ ] Origin and license written

### Blender export that works
`tools/models/blender_kit.py` does all of this for still models.
```python
bpy.ops.export_scene.fbx(filepath=path, use_selection=True, axis_forward="-Z", axis_up="Y",
    apply_scale_options="FBX_SCALE_UNITS", add_leaf_bones=False, bake_anim=False,
    path_mode="STRIP", embed_textures=False)
```
For a character or clip: `bake_anim=True` for clips, `add_leaf_bones=False` always, 30 fps, then check with `asset_info`.

## 13. What exists and what is missing
**Exists**: modular concrete walls, door, window, broken window and flat roof; barrier, dumpster, ammo crate, keycard; street lamp, ceiling and floor lamps; street props of REQ-02 (bench, bin, hydrant, signs, bus stop...); road textures; one rifle; Y Bot and its clips. A bigger library (City Kit, 277 items) belongs to the owner: ask before remaking something.

**Still blocks in the valley base**, likely next requests, in the order the game needs is for the owner to say:
- Player and soldier characters.
- Base buildings, from shared kit pieces, not whole models. Every one can be entered, one floor at level 1:

| Building | Footprint (m) |
|---|---|
| Command | 16 × 12 |
| Dorm with bathroom | 20 × 10 |
| Greenhouse | 20 × 10 |
| Generator | 8 × 8 |
| Mine | 16 × 16 |
| Depot | 16 × 12 |

- Look by level: 1 = tents and containers, 2 = prefab, 3 = concrete.
- Perimeter wall (2.85 m high), wood fence (1.2 m), wire fence (2 m), gate.
- Pines, rocks, plants, ore.

**Cosmetics rule** (future): skins never change the shape, the collision or how visible someone is.

## 14. Questions to ask before starting big work
- Which piece first, and is there a REQ for it?
- Is the size fixed by an animation, a path or the grid?
- Does it need something from the right column of section 3? Then it is an engine request first.
