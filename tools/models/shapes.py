"""Small point helpers shared by the piece scripts."""
import math


def span(a, b):
    return (a, b) if a < b else (b, a)


def ring(cx, cy, cz, rx, rz, n, spin=0.0, f=None):
    """Horizontal ring of points; f(i) scales each radius."""
    out = []
    for i in range(n):
        t = 2 * math.pi * (i + spin) / n
        k = f(i) if f else 1
        out.append((cx + rx * k * math.cos(t), cy, cz + rz * k * math.sin(t)))
    return out


def leaf(p, base, yaw, length, width, rise, mt, **kw):
    """Bent leaf: one triangle up, one down to the tip."""
    c, s = math.cos(yaw), math.sin(yaw)

    def at(along, side, up):
        return base[0] + c * along - s * side, base[1] + up, base[2] + s * along + c * side
    m, w, under = length * .5, width / 2, (base[0], base[1] - 9, base[2])
    p.face([at(0, 0, 0), at(m, -w, rise), at(m, w, rise)], mt, under, **kw)
    p.face([at(m, -w, rise), at(length, 0, rise * .6), at(m, w, rise)], mt, under, **kw)
