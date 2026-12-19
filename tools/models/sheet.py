"""A piece against its reference sheet (skill modelar-por-referencia). The sheet is described in tools/models/sheets/<name>.json:
the picture, metres a pixel, which pixel row is which height, and each orthographic view (its box, the pixel column of x = 0 for
front/back or of z = `metres` for side, and the way the side view faces). Optional: rows = [first, last] to compare (leaves a mannequin out), dark = how dark the piece is drawn; a view may have its own rows and columns.
angles = 3/4 pictures (box, metres_per_pixel, from front/back, turn and up in degrees, centre in metres): put beside mine in angles.png, not measured.

  python tools/models/sheet.py measure <name> [row step]   outline (first and last dark pixel) of every view, row by row, and <out>/views.png enlarged
  python tools/models/sheet.py compare <name> [assets]     renders the pieces in the same views and scale: <out>/compare.png, reference over mine,
                                                           and how far the two outlines are apart
<out> = inbox/sheets/<name> (outside git)."""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BLENDER = os.environ.get("BLENDER", r"C:\Program Files\blender-4.2.9-windows-x64\blender.exe")
BIG = 4  # times the sheet's pixels


def render(sheet, assets, out):
    """Inside Blender."""
    import bmesh
    import bpy
    from math import radians

    from mathutils import Matrix, Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if sheet.get("body"):
        bpy.ops.import_scene.fbx(filepath=os.path.join(assets, sheet["body"]))
        for o in [o for o in bpy.data.objects if o.type == "MESH"]:
            o.name = "BODY"
            hide = sheet.get("hide")
            groups = {g.index for g in o.vertex_groups if hide and g.name.split(":")[-1].startswith(hide)}
            bm = bmesh.new()
            bm.from_mesh(o.data)
            bm.verts.ensure_lookup_table()
            gone = [bm.verts[v.index] for v in o.data.vertices if sum(w.weight for w in v.groups if w.group in groups) > .5]
            bmesh.ops.delete(bm, geom=gone, context="VERTS")
            bm.to_mesh(o.data)
        for m in bpy.data.materials:
            for n in m.node_tree.nodes if m.use_nodes else ():
                if n.type == "BSDF_PRINCIPLED":
                    n.inputs["Base Color"].default_value = (.25, .25, .25, 1)
    for f in sheet["pieces"]:
        bpy.ops.import_scene.fbx(filepath=os.path.join(assets, f))
    for m in bpy.data.materials:  # the _N and _R maps the engine finds beside each picture
        shader = next((n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None) if m.use_nodes else None
        image = next((n.image for n in m.node_tree.nodes if n.type == "TEX_IMAGE" and n.image), None) if shader else None
        path = os.path.splitext(bpy.path.abspath(image.filepath))[0] if image else ""
        for tail in ("_R", "_N") if path and os.path.exists(path + "_N.png") else ():
            t = m.node_tree.nodes.new("ShaderNodeTexImage")
            t.image = bpy.data.images.load(path + tail + ".png")
            t.image.colorspace_settings.name = "Non-Color"
            if tail == "_R":
                m.node_tree.links.new(t.outputs[0], shader.inputs["Roughness"])
            else:
                bump = m.node_tree.nodes.new("ShaderNodeNormalMap")
                m.node_tree.links.new(t.outputs[0], bump.inputs["Color"])
                m.node_tree.links.new(bump.outputs[0], shader.inputs["Normal"])
    sc = bpy.context.scene
    for rig in [o for o in bpy.data.objects if o.type == "ARMATURE"]:  # pose: bone -> axis of the world and degrees, parents first
        for bone, (axis, deg) in sheet.get("pose", {}).items():
            b = next(p for p in rig.pose.bones if p.name.split(":")[-1] == bone)
            m = rig.matrix_world @ b.matrix
            b.matrix = rig.matrix_world.inverted() @ Matrix.Translation(m.translation) @ Matrix.Rotation(radians(deg), 4, axis) @ Matrix.Translation(-m.translation) @ m
            bpy.context.view_layer.update()
    world = sc.world = bpy.data.worlds.new("w")
    world.use_nodes = True
    next(n for n in world.node_tree.nodes if n.type == "BACKGROUND").inputs[0].default_value = (.5, .53, .56, 1)
    cam = sc.camera = bpy.data.objects.new("c", bpy.data.cameras.new("c"))
    sun = bpy.data.objects.new("s", bpy.data.lights.new("s", "SUN"))
    sun.data.energy, sun.data.angle = 4.2, .3
    sc.collection.objects.link(cam)
    sc.collection.objects.link(sun)
    sc.render.engine, sc.view_settings.view_transform = "BLENDER_EEVEE_NEXT", "Standard"
    sc.render.image_settings.color_mode = "RGBA"
    cam.data.type = "ORTHO"
    px = sheet["metres_per_pixel"]
    for name, v in sheet["views"].items():
        x0, y0, x1, y1 = v["box"]
        up = sheet["height"]["metres"] - ((y0 + y1) / 2 - sheet["height"]["pixel"]) * px
        right = ((x0 + x1) / 2 - v["pixel"]) * px  # of the box's middle from the marked column, on the picture
        if name == "side":  # engine +z = Blender -y; the face to the left = seen from +x
            s = 1 if v.get("faces", "left") == "left" else -1
            along = v["metres"] - s * right
            at, way = Vector((s * 4, -along, up)), Vector((-s, 0, 0))
        else:
            s = 1 if name == "front" else -1
            at, way = Vector((v["metres"] + s * right, -s * 4, up)), Vector((0, s, 0))
        cam.location, cam.rotation_euler = at, way.to_track_quat("-Z", "Y").to_euler()
        side = way.cross(Vector((0, 0, 1)))
        sun.rotation_euler = (way - side * .5 * -1 - Vector((0, 0, 1.2))).to_track_quat("-Z", "Y").to_euler()
        sc.render.resolution_x, sc.render.resolution_y = (x1 - x0) * BIG, (y1 - y0) * BIG
        cam.data.ortho_scale = max(x1 - x0, y1 - y0) * px
        for shot, clear in (("all", False), ("alone", True)):  # alone: only the pieces, for the outline
            sc.render.film_transparent = clear
            for o in bpy.data.objects:
                if o.name.startswith("BODY"):
                    o.hide_render = clear
            sc.render.filepath = os.path.join(out, f"{name}_{shot}.png")
            bpy.ops.render.render(write_still=True)
    sc.render.film_transparent = False
    for name, v in sheet.get("angles", {}).items():
        from math import cos, radians, sin
        x0, y0, x1, y1 = v["box"]
        a, u, c = radians(v["turn"]), radians(v["up"]), v["centre"]
        s = 1 if v["from"] == "front" else -1  # a positive turn shows the picture's right side
        away = Vector((s * sin(a) * cos(u), -s * cos(a) * cos(u), sin(u)))
        cam.location = Vector((c[0], -c[2], c[1])) + away * 4
        cam.rotation_euler = (-away).to_track_quat("-Z", "Y").to_euler()
        sun.rotation_euler = (-away - Vector((0, 0, 1.2))).to_track_quat("-Z", "Y").to_euler()
        sc.render.resolution_x, sc.render.resolution_y = (x1 - x0) * 2, (y1 - y0) * 2
        cam.data.ortho_scale = max(x1 - x0, y1 - y0) * v["metres_per_pixel"]
        sc.render.filepath = os.path.join(out, name + "_angle.png")
        bpy.ops.render.render(write_still=True)


def angles(sheet, ref, out):
    from PIL import Image
    pairs = []
    for name, v in sheet.get("angles", {}).items():
        mine = Image.open(os.path.join(out, name + "_angle.png")).convert("RGB")
        pairs += [ref.crop(v["box"]).resize(mine.size, Image.LANCZOS), mine]
    if pairs:
        page = Image.new("RGB", (sum(i.width for i in pairs), max(i.height for i in pairs)), "white")
        x = 0
        for i in pairs:
            page.paste(i, (x, 0))
            x += i.width
        page.save(os.path.join(out, "angles.png"))
        print(os.path.join(out, "angles.png"))


def outline(dark):
    """Row -> (first, last) marked column."""
    import numpy as np
    rows = {}
    for y in range(dark.shape[0]):
        xs = np.flatnonzero(dark[y])
        if len(xs) > 2:
            rows[y] = (int(xs[0]), int(xs[-1]))
    return rows


def main():
    import numpy as np
    from PIL import Image
    what, name = sys.argv[1:3]
    with open(os.path.join(ROOT, "tools/models/sheets", name + ".json"), encoding="utf8") as f:
        sheet = json.load(f)
    out = os.path.join(ROOT, "inbox/sheets", name)
    os.makedirs(out, exist_ok=True)
    ref = Image.open(os.path.join(ROOT, sheet["image"])).convert("RGB")
    limit = sheet.get("dark", 95)  # darker than this = the piece
    views = {k: ref.crop(v["box"]) for k, v in sheet["views"].items()}
    large = {k: im.resize((im.width * BIG, im.height * BIG), Image.LANCZOS) for k, im in views.items()}
    width, tall = sum(im.width + 4 for im in large.values()), max(im.height for im in large.values())

    def row_of(pictures, page, y):
        x = 0
        for im in pictures:
            page.paste(im, (x, y))
            x += im.width + 4
    if what == "measure":
        step = int(sys.argv[3]) if len(sys.argv) > 3 else 6
        page = Image.new("RGB", (width, tall), "white")
        row_of(large.values(), page, 0)
        page.save(os.path.join(out, "views.png"))
        for k, im in views.items():
            x0, y0 = sheet["views"][k]["box"][:2]
            marks = outline(np.asarray(im).max(-1) < limit)
            print(k, "linha:esquerda-direita", " ".join(f"{y + y0}:{a + x0}-{b + x0}" for y, (a, b) in marks.items() if y % step == 0))
        print(os.path.join(out, "views.png"))
        return
    assets = os.path.abspath(sys.argv[3] if len(sys.argv) > 3 else os.path.join(ROOT, "../ProjetoFOB/assets"))
    run = subprocess.run([BLENDER, "-b", "--factory-startup", "--python-exit-code", "1", "--python", os.path.abspath(__file__), "--", name, assets, out],
                         capture_output=True, text=True, errors="replace")
    if run.returncode:
        sys.exit("erro no Blender:\n" + (run.stdout + run.stderr)[-1500:])
    page = Image.new("RGB", (width, tall * 2 + 4), "white")
    row_of(large.values(), page, 0)
    row_of([Image.open(os.path.join(out, f"{k}_all.png")).convert("RGB") for k in views], page, tall + 4)
    page.save(os.path.join(out, "compare.png"))
    for k, im in views.items():
        x0 = sheet["views"][k]["box"][0]
        a, b = (c - x0 for c in sheet["views"][k].get("columns", (x0, x0 + im.width)))
        theirs = outline(np.asarray(im).max(-1)[:, a:b] < limit)
        mine = outline(np.asarray(Image.open(os.path.join(out, f"{k}_alone.png")).resize(im.size))[:, a:b, 3] > 128)
        first, last = sheet["views"][k].get("rows") or sheet.get("rows", (0, 10 ** 6))
        both = sorted(y for y in set(theirs) & set(mine) if first <= y + sheet["views"][k]["box"][1] <= last)
        if not both:
            print(k, "sem linhas em comum")
            continue
        gaps = [(max(abs(theirs[y][0] - mine[y][0]), abs(theirs[y][1] - mine[y][1])), y + sheet["views"][k]["box"][1]) for y in both]
        worst = max(gaps)
        print(f"{k}: contorno a {sum(g[0] for g in gaps) / len(gaps):.1f} pixels em media, pior {worst[0]} na linha {worst[1]} ({len(both)} linhas)")
    print(os.path.join(out, "compare.png"))
    angles(sheet, ref, out)


if __name__ == "__main__":
    if "--" in sys.argv:
        piece, where, to = sys.argv[sys.argv.index("--") + 1:][:3]
        with open(os.path.join(ROOT, "tools/models/sheets", piece + ".json"), encoding="utf8") as f:
            render(json.load(f), where, to)
    else:
        main()
