"""Walks the player of the test game through places, one after the other, and says where it got stuck.

python tools/walk_tour.py <x,z[,y][:photo]> ...    y: the height of the feet to have there (0.4 m off = wrong floor)
The test game must be open (game_test.py up). A place with :name leaves a photo of the follow camera.
"""
import math
import re
import sys

from game_test import question


def where():
    t = question("where player")
    m = re.search(r"x=(\S+) y=(\S+) z=(\S+)", t)
    return (float(m.group(1)), float(m.group(2)) - 0.9, float(m.group(3)), t) if m else sys.exit("erro: " + t)


def main(places):
    question("edit off"), question("pause")
    for p in places:
        at, _, photo = p.partition(":")
        n = [float(v) for v in at.split(",")]
        best, still = 1e9, 0
        while True:
            x, y, z, text = where()
            d = math.hypot(n[0] - x, n[1] - z)
            if d < 0.2:
                break
            still = 0 if d < best - 0.05 else still + 1
            best = min(best, d)
            if still > 6:
                sys.exit("preso a caminho de %s: em %.2f, %.2f, pes a %.2f | %s" % (p, x, z, y, text[:200]))
            question("input 1 move %.3f %.3f" % ((n[0] - x) / d, (n[1] - z) / d))
            question("step %d" % max(1, min(12, int(d / 5 * 60 * 0.8))))
        question("input 1 move 0 0"), question("step 5")
        x, y, z, _ = where()
        if len(n) > 2 and abs(y - n[2]) > 0.4:
            sys.exit("andar errado em %s: pes a %.2f" % (p, y))
        if photo:
            question("resume"), question("wait"), question("pause"), question("photo " + photo)
    print("passou por", len(places), "lugares; em %.2f, %.2f, pes a %.2f" % (x, z, y))


if __name__ == "__main__":
    main(sys.argv[1:])
