"""REQ-02: the 10 street props, built from code in Blender, exported as FBX next to their textures.
Usage: "C:\\Program Files\\blender-4.2.9-windows-x64\\blender.exe" -b --factory-startup --python tools/models/req02_street_props.py -- [folder]
Default folder: inbox/REQ-02 (run tools/textures/req02_textures.py first: the textures must be there). Prints one line per piece.
Coordinates here are Blender's: Z up, +X = engine +X, +Y = engine -Z (front of signs and lights), -Y = engine +Z."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import blender_kit as K  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = args[0] if args else os.path.join(ROOT, "inbox", "REQ-02")


def mats():
    return dict(
        graphite=K.mat("Metal_Graphite", "T_Street_Metal_Graphite"),
        green=K.mat("Metal_Green", "T_Street_Metal_Green"),
        red=K.mat("Metal_Red", "T_Street_Metal_Red", tile=0.5),
        galv=K.mat("Metal_Galvanized", "T_Street_Metal_Galvanized"),
        wood=K.mat("Wood", "T_Street_Wood"),
        concrete=K.mat("Concrete", "T_Street_Concrete", tile=2.0),
        dark=K.mat("Dark", color=(0.04, 0.04, 0.04)),
        led=K.mat("LED_Panel", color=(0.92, 0.93, 0.9)),
        glass=K.mat("Glass_Solid", color=(0.16, 0.2, 0.24)),
        lens_red=K.mat("Lens_Red", color=(0.75, 0.08, 0.06)),
        lens_amber=K.mat("Lens_Amber", color=(0.85, 0.5, 0.05)),
        lens_green=K.mat("Lens_Green", color=(0.08, 0.7, 0.35)),
        band=K.mat("Reflective_Band", color=(0.85, 0.85, 0.82)),
    )


def lamp(m):
    K.cyl((0, 0, 0), (0, 0, 0.6), 0.13, m["graphite"], 16)              # base sleeve
    K.cyl((0, 0, 0.6), (0, 0, 8.0), 0.09, m["graphite"], 16, r2=0.055)  # tapered pole, top at 8 m
    K.cyl((0, 0, 7.82), (1.2, 0, 7.82), 0.04, m["graphite"], 10)        # arm towards +X
    K.box((0.62, 0.26, 0.09), (1.19, 0, 7.84), m["graphite"])           # LED head, ends at x = 1.5
    K.box((0.5, 0.2, 0.01), (1.2, 0, 7.79), m["led"])                   # LED panel underneath


def traffic_light(m):
    K.cyl((0, 0, 0), (0, 0, 0.5), 0.15, m["graphite"], 16)
    K.cyl((0, 0, 0.5), (0, 0, 5.5), 0.1, m["graphite"], 16)
    K.cyl((0, 0, 5.3), (4.0, 0, 5.3), 0.06, m["graphite"], 12)          # arm over the road, 4 m
    hx = 3.7
    K.box((0.32, 0.26, 0.95), (hx, 0, 4.72), m["graphite"])             # signal head under the arm
    K.box((0.55, 0.02, 1.15), (hx, -0.14, 4.72), m["dark"])             # back plate
    for z, lens in ((5.03, "lens_red"), (4.72, "lens_amber"), (4.41, "lens_green")):
        K.cyl((hx, 0.13, z), (hx, 0.15, z), 0.1, m[lens], 16)
        K.box((0.25, 0.16, 0.015), (hx, 0.21, z + 0.12), m["dark"])     # visor
    # pedestrian repeater on the column, facing +Y (engine -Z), centre at 2.5 m
    K.box((0.22, 0.18, 0.46), (0, 0.19, 2.5), m["graphite"])
    for z, lens in ((2.61, "lens_red"), (2.39, "lens_green")):
        K.box((0.15, 0.01, 0.17), (0, 0.285, z), m[lens])


def sign_pole(m):
    K.cyl((0, 0, 0), (0, 0, 2.6), 0.03, m["galv"], 12)


SIGN_QUAD = {"Sign_Speed40": (0.0, 0.5), "Sign_Crosswalk": (0.5, 0.5), "Sign_NoParking": (0.0, 0.0)}


def sign_uv(name):
    u0, v0 = SIGN_QUAD[name]

    def fn(co, n):
        if n.y > 0.9:  # the front: its quarter of the atlas (60 cm -> 0.5). Seen from the front, Blender -X is on the right
            return (u0 + (0.3 - co.x) / 0.6 * 0.5, v0 + co.z / 0.6 * 0.5)
        return (0.75, 0.25)  # back and edge: the plain grey quarter
    return fn


def sign(name, round_):
    m = K.mat(name, "T_Street_Signs")
    K.UV_FN[name] = sign_uv(name)
    if round_:
        K.cyl((0, -0.004, 0.3), (0, 0.004, 0.3), 0.3, m, 32)
    else:
        K.box((0.6, 0.008, 0.6), (0, 0, 0.3), m)


def bin_(m):
    K.box((0.3, 0.3, 0.02), (0, 0, 0.01), m["graphite"])
    K.cyl((0, 0, 0.02), (0, 0, 0.3), 0.04, m["graphite"], 10)            # pedestal
    K.cyl((0, 0, 0.3), (0, 0, 0.95), 0.23, m["green"], 20)              # body
    K.cyl((0, 0, 0.95), (0, 0, 1.0), 0.245, m["graphite"], 20)          # rim
    K.cyl((0, 0, 1.0), (0, 0, 1.001), 0.19, m["dark"], 20)              # opening


def bench(m):
    for x in (-0.78, 0.78):  # side frames
        K.box((0.06, 0.06, 0.43), (x, 0.17, 0.215), m["graphite"])       # front leg
        K.box((0.06, 0.06, 0.43), (x, -0.17, 0.215), m["graphite"])      # back leg
        K.box((0.06, 0.42, 0.05), (x, 0, 0.405), m["graphite"])          # seat bearer
        K.box((0.06, 0.05, 0.45), (x, -0.22, 0.62), m["graphite"], rot=(0.2, 0, 0))  # back support
    for i in range(4):  # seat slats, 1.8 m along X
        K.box((1.8, 0.09, 0.04), (0, 0.15 - i * 0.1, 0.45), m["wood"])
    for z in (0.6, 0.72, 0.84):  # backrest on Blender -Y = engine +Z
        K.box((1.8, 0.035, 0.09), (0, -0.235 - (z - 0.6) * 0.2, z - 0.01), m["wood"], rot=(0.2, 0, 0))


def hydrant(m):
    r = m["red"]
    K.cyl((0, 0, 0), (0, 0, 0.06), 0.15, r, 16)
    K.cyl((0, 0, 0.06), (0, 0, 0.6), 0.11, r, 16)
    K.cyl((0, 0, 0.6), (0, 0, 0.64), 0.13, r, 16)                         # flange
    K.cyl((0, 0, 0.64), (0, 0, 0.76), 0.12, r, 16, r2=0.05)              # bonnet
    K.cyl((0, 0, 0.76), (0, 0, 0.8), 0.03, r, 8)                         # operating nut, top at 0.8 m
    for s in (-1, 1):
        K.cyl((0.1 * s, 0, 0.45), (0.2 * s, 0, 0.45), 0.045, r, 12)       # hose outlets
        K.cyl((0.2 * s, 0, 0.45), (0.23 * s, 0, 0.45), 0.055, r, 12)
    K.cyl((0, 0.1, 0.4), (0, 0.19, 0.4), 0.06, r, 12)                    # pumper outlet (front)


def bollard(m):
    K.cyl((0, 0, 0), (0, 0, 0.84), 0.075, m["graphite"], 16)
    K.cyl((0, 0, 0.84), (0, 0, 0.9), 0.075, m["graphite"], 16, r2=0.05)
    K.cyl((0, 0, 0.7), (0, 0, 0.76), 0.077, m["band"], 16, caps=False)


def drain(m):
    dm = K.mat("Drain_Grate", "T_Street_Drain")
    K.UV_FN["Drain_Grate"] = lambda co, n: ((co.x + 0.45) / 0.9, (co.y + 0.2) / 0.4) if n.z > 0.9 else (0.02, 0.02)
    K.box((0.9, 0.4, 0.02), (0, 0, 0.01), dm)


def bus_stop(m):
    g, gl = m["graphite"], m["glass"]
    for x in (-1.96, 0, 1.96):  # posts at the back (engine +Z)
        K.box((0.08, 0.08, 2.48), (x, -0.76, 1.24), g)
    K.box((4.0, 1.6, 0.12), (0, 0, 2.54), g)                              # flat roof, top at 2.6 m
    K.box((3.84, 0.02, 2.1), (0, -0.76, 1.2), gl)                         # back wall (solid "glass")
    for x in (-1.96, 1.96):
        K.box((0.02, 0.72, 2.1), (x, -0.38, 1.2), gl)                     # side wings
        K.box((0.06, 0.06, 2.48), (x, 0.0, 1.24), g)                      # front edge of the wings
    K.box((3.84, 0.05, 0.06), (0, -0.76, 0.12), g)                        # bottom rail
    K.box((2.4, 0.34, 0.04), (0, -0.55, 0.46), m["wood"])                 # built-in bench
    for x in (-1.0, 1.0):
        K.box((0.05, 0.3, 0.44), (x, -0.57, 0.22), g)


PIECES = [
    ("SM_Street_Lamp_A", lamp), ("SM_Street_TrafficLight_A", traffic_light), ("SM_Street_Sign_Pole_A", sign_pole),
    ("SM_Street_Sign_Speed40", lambda m: sign("Sign_Speed40", True)),
    ("SM_Street_Sign_Crosswalk", lambda m: sign("Sign_Crosswalk", False)),
    ("SM_Street_Sign_NoParking", lambda m: sign("Sign_NoParking", True)),
    ("SM_Street_Bin_A", bin_), ("SM_Street_Bench_A", bench), ("SM_Street_Hydrant_A", hydrant),
    ("SM_Street_Bollard_A", bollard), ("SM_Street_Drain_A", drain), ("SM_Street_BusStop_A", bus_stop),
]

for name, build in PIECES:
    K.reset(OUT)
    build(mats())
    print(f"{name}: {K.finish(name, OUT)} triangulos")
