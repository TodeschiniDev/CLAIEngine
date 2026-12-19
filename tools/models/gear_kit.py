"""Shapes of the character's hard gear, made from points read off a reference sheet (skill modelar-por-referencia)."""
from mathutils import Vector
from mathutils.bvhtree import BVHTree

from gear_mats import PLT, POL, RUB


def armour(p, at, points, faces, mt=POL, deep=5.0, bevel=1.1, px=.002, inward=None, edge=PLT, mirror=True, worn=None):
    """A hard plate of several facets: `points` name -> the sheet's (dx, height, depth), `faces` strings of names ("+abc": of the
    lighter plate). The border is bevelled (in `edge`; plates that are not polymer: in `worn`) and goes `deep` pixels in, the way `inward(point)` says."""
    light = {f[1:] for f in faces if f[0] == "+"}
    faces = [f.lstrip("+") for f in faces]
    for s in (1, -1) if mirror else (1,):
        q = {k: at(s * v[0], *v[1:]) for k, v in points.items()}
        edges = [(f[i], f[(i + 1) % len(f)]) for f in faces for i in range(len(f))]
        border = [e for e in edges if (e[1], e[0]) not in edges and edges.count(e) == 1 and not (mirror and points[e[0]][0] == points[e[1]][0] == 0)]
        middle = sum(q.values(), Vector()) / len(q)
        inner, low, root = {}, {}, {}
        for k in {k for e in border for k in e}:
            way = inward(q[k]).normalized()
            into = sum(((q[a if b == k else b] - q[k]).normalized() for a, b in border if k in (a, b)), Vector())
            if into.length < .25 or into.dot(middle - q[k]) < 0:
                into = middle - q[k]
            into = into - way * into.dot(way)
            if mirror and points[k][0] == 0:
                into.x = 0  # the two halves stay joined
            inner[k] = q[k] + into.normalized() * bevel * 1.3 * px
            low[k], root[k] = q[k] + way * bevel * px, q[k] + way * deep * px
        top = {**q, **inner}
        for f in faces:
            pts = [top[k] for k in f]
            c = sum(pts, Vector()) / len(pts)
            p.face(pts, PLT if f in light else mt, c + inward(c).normalized() * .02)
        for a, b in border:
            c = (q[a] + q[b]) / 2
            back = c + (middle - c) * .25 + inward(c).normalized() * .012
            p.face([top[a], top[b], low[b], low[a]], edge if mt == POL else worn or mt, back)
            p.face([low[a], low[b], root[b], root[a]], mt, back)


def tree_of(p, start=0):
    vs, fs = [], []
    for f in p.faces[start:]:
        fs.append(range(len(vs), len(vs) + len(f[0])))
        vs += f[0]
    return BVHTree.FromPolygons(vs, fs)


def slot(p, tree, a, b, half, way, mt=RUB, high=.0007, parts=4):
    """A dark slot from point a to b, `half` metres to each side, laid piece by piece on what is under it along `way`."""
    a, b, way = Vector(a), Vector(b), Vector(way).normalized()
    side, cut = (b - a).cross(way).normalized() * half, []
    for k in range(parts + 1):
        c = a + (b - a) * k / parts
        hits = [tree.ray_cast(c + side * e - way * .3, way)[0] for e in (1, -1)]
        if None in hits:
            return
        cut.append([hits[0] + way * .002, hits[0] - way * high, hits[1] - way * high, hits[1] + way * .002])
    p.loft(cut, mt)
