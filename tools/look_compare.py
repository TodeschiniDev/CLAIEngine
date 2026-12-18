"""Side by side: the test game (map vitrine) and the owner's reference pictures, same moments.

python tools/look_compare.py            the test game must be open on vitrine (game_test.py up --map vitrine)
Writes build/look_compare.png (game left, reference right): day on top, dusk below.
Views: the camera in the editor (edit go x z distance, edit turn, edit look), the hour by tunable HOUR.
"""
import os
import subprocess
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = os.path.join(ROOT, "..", "ProjetoFOB")
SHOTS = os.path.join(ROOT, "..", "ProjetoFOB-teste", "screenshots")
REF = os.path.join(GAME, "references", "visual_target")
VIEW = ["edit on", "edit go 4 2 40", "edit turn 20", "edit look 5"]
MOMENTS = [("12", "look_day", "command_day.jpg"), ("18.9", "look_dusk", "command_dusk.jpg")]


def main():
    ask = VIEW[:]
    for hour, name, _ in MOMENTS:
        ask += [f"edit tune HOUR {hour}", "step 3", f"photo {name}"]
    out = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "game_test.py"), "ask", *ask],
                         capture_output=True, text=True)
    if out.stdout.count("foto salva") != len(MOMENTS):
        sys.exit("erro: " + out.stdout[-300:] + out.stderr[-300:])
    w, h = 640, 400
    sheet = Image.new("RGB", (2 * w, h * len(MOMENTS)))
    for i, (_, name, ref) in enumerate(MOMENTS):
        sheet.paste(Image.open(os.path.join(SHOTS, name + ".png")).resize((w, h)), (0, i * h))
        r = Image.open(os.path.join(REF, ref))
        sheet.paste(r.resize((w, int(w * r.height / r.width))).crop((0, 0, w, h)), (w, i * h))
    path = os.path.join(ROOT, "engine", "build", "look_compare.png")
    sheet.save(path)
    print("comparacao:", path)


if __name__ == "__main__":
    main()
