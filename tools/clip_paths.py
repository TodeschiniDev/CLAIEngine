"""The path of the body in each crossing and where the piece falls in it, from the animation into the game's
crossing.lua (<clips> block).

python tools/clip_paths.py [--game ../ProjetoFOB] [--check]
Each line of the block names its file and where the clip begins: "-- <file under assets/> from <s>".
The second half, where the piece's middle falls (engine/tools/crossing_fit.cpp, a few seconds each):
"-- <piece> at <m along it> until <release s> [wall <height it was made for> <4 times of the fit>]".
--check looks only at the paths (fast), writes nothing and fails when a line does not match its animation. Missing files (no assets): skipped.
"""
import argparse
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOL = os.path.join(ROOT, "engine", "build", "Release", "asset_info.exe")
FIT = os.path.join(ROOT, "engine", "build", "Release", "crossing_fit.exe")
BLOCK = re.compile(r"-- <clips>.*?-- </clips>", re.S)
LINE = re.compile(r'(  if kind == "(\w+)" then return \{ )(.*?)( \} end  -- (\S+) from ([\d.]+))')

MIDDLE = re.compile(r'(  if kind == "(\w+)" then return )([\d.]+)( end  -- (\S+) at ([\d.]+) until ([\d.]+)(?: wall ([\d. ]+))?)\n')


def read_path(model, begin):
    out = subprocess.run([TOOL, model, "--caminho", begin], capture_output=True, text=True)
    if out.returncode:
        sys.exit(f"{model}: {out.stdout.strip()}")
    return out.stdout.strip()


def update(text, assets, read=read_path):
    """(text with the paths of the animations, [kinds that changed])."""
    block = BLOCK.search(text)
    if not block:
        return text, []
    changed = []

    def line(m):
        model = os.path.join(assets, m[5])
        if not os.path.exists(model):
            return m[0]
        path = read(model, m[6])
        if path != m[3]:
            changed.append(m[2])
        return m[1] + path + m[4]

    return text[:block.start()] + LINE.sub(line, block[0]) + text[block.end():], changed


def find_middle(game, character, clip, begin, path, piece, along, until, wall):
    command = [FIT, character, clip, begin, os.path.join(game, "game", "collision", piece + ".col"), along, until, path]
    out = subprocess.run(command + (["--wall", *wall.split()] if wall else []), capture_output=True, text=True)
    if out.returncode:
        sys.exit(f"{clip}: {out.stdout.strip()}")
    return out.stdout.split()[0]


def update_middles(text, game, character, find=find_middle):
    """(text with the middles found, ["kind old -> new"])."""
    block = BLOCK.search(text)
    if not block:
        return text, []
    clips = {m[2]: (m[5], m[6], m[3]) for m in LINE.finditer(block[0])}
    changed = []

    def line(m):
        file, begin, path = clips[m[2]]
        clip = os.path.join(game, "assets", file)
        if not os.path.exists(clip) or not os.path.exists(character):
            return m[0]
        middle = find(game, character, clip, begin, path, *m.groups()[4:8])
        if middle != m[3]:
            changed.append(f"{m[2]} {m[3]} -> {middle}")
        return m[1] + middle + m[4] + "\n"

    return text[:block.start()] + MIDDLE.sub(line, block[0]) + text[block.end():], changed


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--game", default=os.path.join(ROOT, "..", "ProjetoFOB"))
    p.add_argument("--character", default="player/ybot.fbx", help="under assets/")
    p.add_argument("--check", action="store_true")
    a = p.parse_args()
    lua = os.path.join(a.game, "game", "crossing.lua")
    with open(lua, encoding="utf-8", newline="") as f:
        text = f.read()
    new, changed = update(text, os.path.join(a.game, "assets"))
    if changed and a.check:
        sys.exit(f"animacao diferente do caminho em crossing.lua: {', '.join(changed)} (python tools/clip_paths.py)")
    middles = []
    if not a.check:
        new, middles = update_middles(new, a.game, os.path.join(a.game, "assets", a.character))
    if changed or middles:
        with open(lua, "w", encoding="utf-8", newline="") as f:
            f.write(new)
    print("caminhos:", f"{', '.join(changed)} refeitos" if changed else "iguais as animacoes", *(["| distancias:", ", ".join(middles) or "iguais"] if not a.check else []))


if __name__ == "__main__":
    main()
