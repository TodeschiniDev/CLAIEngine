---
name: modelar-por-referencia
description: Build a 3D model or texture that matches a reference image of the owner's (character gear, body, weapon, prop, building, vehicle), by measuring the drawing and comparing the render against it in the same views. Use whenever a piece is made or redone from an image, sheet or concept ("faz igual a referência", "modela isso", "modele a mochila"), and when a model made earlier is said to look far from its reference. Not for pieces without any reference image.
---

# Modelling from a reference

Why: the balaclava made by eye was rejected ("muito longe da referência"); the same piece measured on the sheet was approved at once (19/12/2026). The owner wants this every time. Never judge likeness from memory or from my render alone: only side by side, same view, same scale.

## 1. Read the reference
- Look at the whole sheet, then every view and callout enlarged. Read text files beside it (triangles, bones, materials).
- List what the piece IS before any code: soft or hard, one part or several, what is joined to what, which tones are light or dark, what is texture and what is volume. (Mistake made: a cloth cowl modelled as a helmet.)
- Standing owner decisions win over the drawing (no lights on the character).
- No orthographic views: use the 3/4 picture for proportions against a known size, say so to him, and ask for a sheet if the piece is important.

## 2. Measure
- Write `tools/models/sheets/<name>.json` (copy `balaclava.json`): picture, metres a pixel, a row of known height, box and centre column of each view.
- Scale: from a real size (head, hand, door), checked against the full-figure picture.
- `python tools/models/sheet.py measure <name>`: outline numbers and `views.png` enlarged. Read inner features (edges, seams, holes) off that picture too.
- Views disagree in drawings: front and side rule, top only for the kind of curve.

## 3. Build in the sheet's pixels
- All numbers in the script are the drawing's pixels, turned to metres in one place (`head_shape.py` is the example: front x, height, side depth). No offsets guessed in metres.
- Round forms: rings from width/front/back tables. Hard plates: points (front x, height, side depth) and facets, bevelled border (`armour` in `gear_head.py`). Kit: `prop_kit.py`; materials: `gear_mats.py`.
- Drawn detail (seams, emblems, folds, faces) goes into the piece's own texture, projected from the view it is drawn in (`cowl_textures.py`): use his drawing itself, do not redraw it.
- Cloth: simulate it (`body_cloth.py`: give it more cloth than the body needs, hold it at straps and seams), bake the folds on a light mesh. Beats any fold made by hand.
- The body underneath must not dictate the shape: hide it (`wear` item `hides = true`) instead of inflating the piece.
- Output to `inbox/sheets/<name>/assets/gear` (or the like), NOT to ProjetoFOB/assets: his game reads that folder. Materials need their textures there too.

## 4. Compare and correct
- `python tools/models/sheet.py compare <name> <assets folder>`: reference over mine, plus how many pixels the outlines are apart. Goal: 2 or less on average; explain what is over.
- Look at compare.png and write the differences down by part (outline, proportion, parts joined, tones, seams, texture), fix, again. At least 2 rounds; stop when what is left is small or is a limit of mine.
- Characters: `pose` in the json puts the skeleton in the sheet's pose; then try the game's own clips on it in Blender before showing.
- Also a 3/4 view when the sheet has one (`angles` in the json, gives angles.png): flat views hide wrong depth and flat tones. Plates need their light rubbed corners (`EDG`).
- Check size and place on the body against the full-body sheet too.

## 5. Show the owner, then the game
- Send him compare.png (SendUserFile, reference over mine) with the differences that REMAIN, plainly. Do not call it close: let him.
- Game only after his yes: copy to `ProjetoFOB/assets`, test still and moving, photo in the game's light, usual delivery. Update `docs/decisoes/<topic>.md`.

## Limits (say them early)
- Strong: hard pieces, cloth that follows the body, emblems. Loose cloth: by simulation. Weak: faces, hands, hair: offer a generated or ready-made base (cost: his yes) and fit it to the same measures.
- A drawing has black outlines and painted light; the model does not. Compare shape and tone, not line.
