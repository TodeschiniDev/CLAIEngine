"""Contact sheet of vitrine photos, to look at many pieces at once.
python tools/models/photo_sheet.py <folder> <out.png> [view=tres_quartos] [name filter] [columns=4] [cell=480]"""
import glob
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
a = sys.argv[1:] + [""] * 6
folder, out, view, only, cols, cell = a[0], a[1], a[2] or "tres_quartos", a[3], int(a[4] or 4), int(a[5] or 480)
shots = []
for f in sorted(glob.glob(os.path.join(folder, "*.fbx"))):
    name = os.path.splitext(os.path.basename(f))[0]
    if only and not any(o in name for o in only.split(",")):
        continue
    with tempfile.TemporaryDirectory() as d:
        r = subprocess.run([ROOT + "/engine/build/Release/vitrine.exe", "modelo", f, d], capture_output=True, text=True, errors="replace")
        pic = os.path.join(d, view + ".png")
        if r.returncode or not os.path.exists(pic):
            print("FALHA", name, (r.stdout + r.stderr)[-300:])
            continue
        if any(w in (r.stdout + r.stderr).lower() for w in ("aviso", "falta", "erro")):
            print(name, r.stdout.strip()[-300:])
        im = Image.open(pic).convert("RGB")
        im.thumbnail((cell, cell))
        ImageDraw.Draw(im).text((6, 4), name, fill=(255, 255, 0))
        shots.append(im.copy())
h = max(i.height for i in shots)
sheet = Image.new("RGB", (cols * cell, h * -(-len(shots) // cols)))
for i, im in enumerate(shots):
    sheet.paste(im, (i % cols * cell, i // cols * h))
sheet.save(out)
print(len(shots), "fotos")
