"""Mesh kit for game pieces, typed in ENGINE axes (metres, +X right, +Y up, +Z). Runs inside Blender (headless).
Each piece is a function marked @piece(name, triangle limit, size, tolerance). run() builds, checks (size, triangles,
coplanar overlaps = flicker, since the engine draws both sides) and exports FBX. UVs: metres / tile, measured before at()."""
import math
import os
import sys
from contextlib import contextmanager

import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

MATS = {}    # name -> dict(tex, color, tile=(u metres, v metres))
PIECES = []  # (name, limit, size, tolerance, function)


def mat(name, tex=None, color=(0.8, 0.8, 0.8), tile=1.0):
    MATS[name] = dict(tex=tex, color=color, tile=tile if isinstance(tile, tuple) else (tile, tile))
    return name


def piece(name, limit, size=None, tol=0.05):
    def deco(fn):
        PIECES.append((name, limit, size, tol, fn))
        return fn
    return deco


def newell(pts):
    n = Vector((0, 0, 0))
    for a, b in zip(pts, pts[1:] + pts[:1]):
        n += Vector(a).cross(Vector(b))
    return n


class Piece:
    def __init__(self):
        self.faces = []  # (points, material, smooth, uvs)
        self.m = Matrix.Identity(4)

    @contextmanager
    def at(self, pos=(0, 0, 0), ry=0, rx=0, rz=0, scale=1):
        """Everything added inside is turned (degrees) and moved."""
        old = self.m
        r = Matrix.Rotation(math.radians(ry), 4, "Y") @ Matrix.Rotation(math.radians(rx), 4, "X") @ Matrix.Rotation(math.radians(rz), 4, "Z")
        self.m = old @ Matrix.Translation(pos) @ r @ Matrix.Scale(scale, 4)
        yield self
        self.m = old

    def face(self, pts, mt, out=None, smooth=False, grain=None, off=(0, 0), uv=None):
        """One polygon. `out`: a point behind it (inside the solid), to turn the normal outward."""
        clean = []
        for q in pts:
            q = Vector(q)
            if not any((q - c).length < 1e-5 for c in clean):
                clean.append(q)
        if len(clean) < 3 or newell(clean).length < 1e-7:
            return
        n = newell(clean).normalized()
        if out is not None and n.dot(sum(clean, Vector()) / len(clean) - Vector(out)) < 0:
            clean.reverse()
            n = -n
        tu, tv = MATS[mt]["tile"]
        ax = max(range(3), key=lambda i: abs(n[i]))
        a, b = [(2, 1), (0, 2), (0, 1)][ax]
        if grain == b:
            a, b = b, a
        uvs = [uv(q, n) if uv else ((q[a] + off[0]) / tu, (q[b] + off[1]) / tv) for q in clean]
        self.faces.append(([self.m @ q for q in clean], mt, smooth, uvs))

    def box(self, x0, x1, y0, y1, z0, z1, mt, bevel=0.0, flat="", skip="", smooth=False, **kw):
        """Box with chamfered edges. `flat`: sides whose edges stay sharp; `skip`: sides not made (also sharp).
        Sides are named x X y Y z Z (small = minus, capital = plus)."""
        lo, hi = (x0, y0, z0), (x1, y1, z1)
        sharp = set(flat) | set(skip)
        c = tuple((a + b) / 2 for a, b in zip(lo, hi))
        side = lambda ax, s: ("XYZ" if s else "xyz")[ax]

        def pt(ax, corner):  # the corner point lying on the side of axis `ax`
            q = []
            for i in range(3):
                v = hi[i] if corner[i] else lo[i]
                if i != ax and side(ax, corner[ax]) not in sharp and side(i, corner[i]) not in sharp:
                    v += -bevel if corner[i] else bevel
                q.append(v)
            return q

        for ax in range(3):
            i, j = [k for k in range(3) if k != ax]
            for s in (0, 1):
                if side(ax, s) in skip:
                    continue
                cs = []
                for n, (u, v) in enumerate(((0, 0), (1, 0), (1, 1), (0, 1))):
                    k = [0, 0, 0]
                    k[ax], k[i], k[j] = s, u, v
                    if bevel and side(ax, s) in sharp and side(i, u) not in sharp and side(j, v) not in sharp:
                        two = []  # a sharp side still loses the corner that the bevel of its neighbours cuts
                        for m, w in ((i, u), (j, v)):
                            q = [(hi if k[a] else lo)[a] for a in range(3)]
                            q[m] += -bevel if w else bevel
                            two.append(q)
                        cs += two if n % 2 else two[::-1]
                    else:
                        cs.append(pt(ax, k))
                self.face(cs, mt, c, smooth, **kw)
            if bevel:
                for u in (0, 1):
                    for v in (0, 1):
                        if side(i, u) in sharp or side(j, v) in sharp:
                            continue
                        e = []
                        for s in (0, 1):
                            k = [0, 0, 0]
                            k[ax], k[i], k[j] = s, u, v
                            e.append((pt(i, k), pt(j, k)))
                        self.face([e[0][0], e[0][1], e[1][1], e[1][0]], mt, c, smooth, **kw)
        if bevel:
            for k in [(a, b, d) for a in (0, 1) for b in (0, 1) for d in (0, 1)]:
                if not any(side(a, k[a]) in sharp for a in range(3)):
                    self.face([pt(0, k), pt(1, k), pt(2, k)], mt, c, smooth, **kw)

    def cyl(self, p0, p1, r, mt, seg=12, r1=None, caps="01", smooth=True, spin=0.0, **kw):
        """Cylinder or cone from p0 to p1. seg=4 gives a square bar (r = half diagonal)."""
        p0, p1 = Vector(p0), Vector(p1)
        d = (p1 - p0).normalized()
        a = d.cross(Vector((0, 1, 0)) if abs(d.y) < 0.9 else Vector((1, 0, 0))).normalized()
        b = d.cross(a)
        r1 = r if r1 is None else r1
        ring = lambda c, q: [c + (a * math.cos(t) + b * math.sin(t)) * q for t in
                             [2 * math.pi * (i + spin) / seg for i in range(seg)]]
        lo, hi, c = ring(p0, r), ring(p1, r1), (p0 + p1) / 2
        for i in range(seg):
            j = (i + 1) % seg
            self.face([lo[i], lo[j], hi[j], hi[i]], mt, c, smooth and seg > 5, **kw)
        if "0" in caps and r > 0:
            self.face(lo, mt, c, **kw)
        if "1" in caps and r1 > 0:
            self.face(hi, mt, c, **kw)

    def bar(self, p0, p1, w, mt, caps="", **kw):
        """Square bar of side w."""
        self.cyl(p0, p1, w / math.sqrt(2), mt, 4, caps=caps, smooth=False, spin=0.5, **kw)

    def extrude(self, prof, axis, a0, a1, mt, caps=True, closed=True, cap_mat=None, **kw):
        """Profile (list of 2D points, the two other axes in order) pulled along axis 0, 1 or 2 from a0 to a1."""
        i, j = [k for k in range(3) if k != axis]

        def q(u, v, a):
            r = [0, 0, 0]
            r[axis], r[i], r[j] = a, u, v
            return r
        area = sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(prof, prof[1:] + prof[:1]))
        if area < 0:
            prof = prof[::-1]
        pairs = list(zip(prof, prof[1:] + prof[:1])) if closed else list(zip(prof, prof[1:]))
        for (u0, v0), (u1, v1) in pairs:
            nu, nv = v1 - v0, u0 - u1  # outward for a counter-clockwise profile
            mid = q((u0 + u1) / 2 - nu * 0.01, (v0 + v1) / 2 - nv * 0.01, (a0 + a1) / 2)
            self.face([q(u0, v0, a0), q(u1, v1, a0), q(u1, v1, a1), q(u0, v0, a1)], mt, mid, **kw)
        if caps:
            for a, other in ((a0, a1), (a1, a0)):
                inside = q(prof[0][0], prof[0][1], a + (other - a) * 0.5)
                pts = [q(u, v, a) for u, v in prof]
                n = newell([Vector(t) for t in pts])
                if (n[axis] > 0) != (a > other):
                    pts.reverse()
                self.face(pts, cap_mat or mt, None, **kw)

    def loft(self, rings, mt, caps=(True, True), smooth=False, **kw):
        """Skin between rings of the same number of points (rocks, crowns, sacks)."""
        rings = [[Vector(q) for q in r] for r in rings]
        mids = [sum(r, Vector()) / len(r) for r in rings]
        for k in range(len(rings) - 1):
            c = (mids[k] + mids[k + 1]) / 2
            n = len(rings[k])
            for i in range(n):
                j = (i + 1) % n
                self.face([rings[k][i], rings[k][j], rings[k + 1][j], rings[k + 1][i]], mt, c, smooth, **kw)
        c = sum(mids, Vector()) / len(mids)
        if caps[0]:
            self.face(rings[0], mt, c, smooth, **kw)
        if caps[1]:
            self.face(rings[-1], mt, c, smooth, **kw)

    def wall(self, x0, x1, y0, y1, z0, z1, out, inn, edge, holes=(), trim=None, tw=0.06, cuts=(), vfix=None):
        """Wall along X, outside on +Z, with real rectangular holes (hx0, hx1, hy0, hy1). Cut as a grid: no T-junctions.
        `trim`: material painted on a tw-wide strip around each hole, both sides. `vfix(y)`: height used for the UV."""
        xs, ys = {x0, x1}, {y0, y1} | {c for c in cuts if y0 < c < y1}
        for h in holes:
            for s, lo, hi, a, b in ((xs, x0, x1, h[0], h[1]), (ys, y0, y1, h[2], h[3])):
                s |= {a, b}
                if trim:
                    s |= {max(lo, a - tw), min(hi, b + tw)}
        xs, ys = sorted(xs), sorted(ys)
        inside = lambda x, y, g=0.0: any(h[0] - g < x < h[1] + g and h[2] - g < y < h[3] + g for h in holes)
        for a, b in zip(xs, xs[1:]):
            for c, d in zip(ys, ys[1:]):
                mx, my = (a + b) / 2, (c + d) / 2
                if inside(mx, my):
                    continue
                strip = trim and inside(mx, my, tw)
                off = (0, vfix(my) - my if vfix else 0)
                for z, m, s in ((z1, out, 1), (z0, inn, -1)):
                    self.face([(a, c, z), (b, c, z), (b, d, z), (a, d, z)], trim if strip else m, (mx, my, z - s), off=off)
                ex, ey = 1e-4, 1e-4  # sides of this cell that look at a hole or at the end of the wall
                for x, dx in ((a, -1), (b, 1)):
                    if x in (x0, x1) or inside(x + dx * ex, my):
                        self.face([(x, c, z0), (x, d, z0), (x, d, z1), (x, c, z1)], edge, (x - dx, my, 0), off=off)
                for y, dy in ((c, -1), (d, 1)):
                    if y in (y0, y1) or inside(mx, y + dy * ey):
                        self.face([(a, y, z0), (b, y, z0), (b, y, z1), (a, y, z1)], edge, (mx, y - dy, 0))

    # ---- measures and checks
    def tris(self):
        return sum(len(f[0]) - 2 for f in self.faces)

    def bounds(self):
        ps = [q for f in self.faces for q in f[0]]
        return [min(q[i] for q in ps) for i in range(3)], [max(q[i] for q in ps) for i in range(3)]

    def overlaps(self):
        """Pairs of faces on the same plane, looking the same way, covering each other by more than 1 cm2."""
        planes, bad = {}, []
        for f in self.faces:
            n = newell(f[0]).normalized()
            d = n.dot(f[0][0])
            for k in (math.floor(d / 0.004), math.floor(d / 0.004) + 1):
                planes.setdefault((round(n.x, 2) + 0.0, round(n.y, 2) + 0.0, round(n.z, 2) + 0.0, k), []).append((f[0], n, d))
        seen = set()
        for group in planes.values():
            for i, (a, n, da) in enumerate(group):
                for b, _, db in group[i + 1:]:
                    key = (id(a), id(b))
                    if abs(da - db) > 0.002 or key in seen:
                        continue
                    seen.add(key)
                    area, c = _common_area(a, b, n)
                    if area > 1e-4:
                        bad.append((c, n))
        return bad

    def exposed(self, bad, free=0.3):
        """Of those overlaps, the ones that can be seen: some ray leaves them for at least `free` metres
        and they are not inside another solid."""
        vs, fs = [], []
        for f in self.faces:
            fs.append(range(len(vs), len(vs) + len(f[0])))
            vs.extend(f[0])
        tree, seen = BVHTree.FromPolygons(vs, fs), []
        for c, n in bad:
            u = n.orthogonal().normalized()
            v = n.cross(u)
            rays = [(n + (u * math.cos(t) + v * math.sin(t)) * k).normalized() for k in (.3, 1, 3) for t in (.1, .9, 1.7, 2.5, 3.2, 4, 4.8, 5.6)]
            inside = open_ = 0
            for d in rays:
                o, turns, first = c + n * .004, 0, None
                for _ in range(40):  # every face crossed: leaving a solid counts +1, entering -1
                    q, nn, _i, _d = tree.ray_cast(o, d)
                    if q is None:
                        break
                    first = first or (q - c).length
                    turns += 1 if nn.dot(d) > 0 else -1
                    o = q + d * 1e-4
                inside += turns > 0
                open_ += first is None or first > free
            if inside < len(rays) / 2 and open_:
                seen.append(tuple(round(x, 2) for x in c))
        return seen


def _common_area(a, b, n):
    u = n.orthogonal().normalized()
    v = n.cross(u)
    depth = n.dot(a[0])
    poly = [(q.dot(u), q.dot(v)) for q in a]
    clip = [(q.dot(u), q.dot(v)) for q in b]
    for (x0, y0), (x1, y1) in zip(clip, clip[1:] + clip[:1]):
        side = lambda q: (x1 - x0) * (q[1] - y0) - (y1 - y0) * (q[0] - x0)
        out = []
        for p, q in zip(poly, poly[1:] + poly[:1]):
            sp, sq = side(p), side(q)
            if sp >= 0:
                out.append(p)
            if sp * sq < 0:
                t = sp / (sp - sq)
                out.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t))
        poly = out
        if len(poly) < 3:
            return 0, None
    c = [sum(q[i] for q in poly) / len(poly) for i in (0, 1)]
    return abs(sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(poly, poly[1:] + poly[:1]))) / 2, u * c[0] + v * c[1] + n * depth


def to_object(p, name, texdir):
    """Blender object of a piece (engine x, y, z -> Blender x, -z, y)."""
    verts, faces, uvs, mats, index = [], [], [], [], {}
    for pts, mt, smooth, uv in p.faces:
        ids = []
        for q in pts:
            k = (round(q.x, 5), round(q.y, 5), round(q.z, 5))
            if k not in index:
                index[k] = len(verts)
                verts.append((q.x, -q.z, q.y))
            ids.append(index[k])
        if mt not in mats:
            mats.append(mt)
        if len(set(ids)) >= 3:
            faces.append((ids, mats.index(mt), smooth))
            uvs.extend(uv)
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], [f[0] for f in faces])
    for m in mats:
        me.materials.append(_material(m, texdir))
    layer = me.uv_layers.new(name="UVMap")
    for i, uv in enumerate(uvs):
        layer.data[i].uv = uv
    for pl, (_, mi, smooth) in zip(me.polygons, faces):
        pl.material_index, pl.use_smooth = mi, smooth
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    return o


def _material(name, texdir):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    d = MATS[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    bsdf.inputs["Base Color"].default_value = (*d["color"], 1)
    if d["tex"]:
        t = m.node_tree.nodes.new("ShaderNodeTexImage")
        t.image = bpy.data.images.load(os.path.join(texdir, d["tex"] + ".png"), check_existing=True)
        m.node_tree.links.new(t.outputs["Color"], bsdf.inputs["Base Color"])
    return m


def export(p, name, out):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    o = to_object(p, name, out)
    bpy.context.view_layer.objects.active = o
    o.select_set(True)
    if any(f[2] for f in p.faces):
        sm = [pl.use_smooth for pl in o.data.polygons]
        bpy.ops.object.shade_smooth_by_angle(angle=math.radians(50), keep_sharp_edges=True)
        o.data.polygons.foreach_set("use_smooth", sm)
    bpy.ops.export_scene.fbx(filepath=os.path.join(out, name + ".fbx"), use_selection=True, axis_forward="-Z", axis_up="Y",
                             apply_scale_options="FBX_SCALE_UNITS", add_leaf_bones=False, bake_anim=False,
                             path_mode="STRIP", embed_textures=False)


def build(name):
    fn = next(x[4] for x in PIECES if x[0] == name)
    p = Piece()
    fn(p)
    return p


def run(default_out):
    """Command line: -- [out folder] [name filter]. One line per piece; PROBLEMA marks what must be fixed."""
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    out = args[0] if args else default_out
    bad_count = 0
    for name, limit, size, tol, fn in PIECES:
        if len(args) > 1 and args[1] not in name:
            continue
        p = Piece()
        fn(p)
        lo, hi = p.bounds()
        dims = [h - l for l, h in zip(lo, hi)]
        bad = []
        if p.tris() > limit:
            bad.append("triangulos")
        if size and any(s and abs(d - s) > (tol if tol < 0.03 else tol * s) + 1e-4 for d, s in zip(dims, size)):
            bad.append(f"medida pedida {size}")
        ov = p.overlaps()
        if ov:
            bad.append(f"{len(ov)} sobrepostas em {[tuple(round(v, 2) for v in c) for c, _ in ov[:3]]}")
        export(p, name, out)
        bad_count += bool(bad)
        print(f"PECA {name} | {p.tris()}/{limit} | {dims[0]:.2f} x {dims[1]:.2f} x {dims[2]:.2f} | y {lo[1]:.2f}"
              f" | mat {len({f[1] for f in p.faces})}" + (" | PROBLEMA " + "; ".join(bad) if bad else ""))
    print(f"PECA fim: {bad_count} com problema")
