"""The path of the body in each crossing, read from its animation into the game's behaviors.lua (<clips> block).

python tools/clip_paths.py [--game ../Fatia1] [--check]
Each line of the block names its file and where the clip begins: "-- <file under assets/> from <s>".
--check writes nothing and fails when a line does not match its animation. Missing files (no assets): skipped.
"""
import argparse
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOL = os.path.join(ROOT, "engine", "build", "Release", "asset_info.exe")
BLOCK = re.compile(r"-- <clips>.*?-- </clips>", re.S)
LINE = re.compile(r'(  if kind == "(\w+)" then return \{ )(.*?)( \} end  -- (\S+) from ([\d.]+))')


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


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--game", default=os.path.join(ROOT, "..", "Fatia1"))
    p.add_argument("--check", action="store_true")
    a = p.parse_args()
    lua = os.path.join(a.game, "game", "behaviors.lua")
    with open(lua, encoding="utf-8", newline="") as f:
        text = f.read()
    new, changed = update(text, os.path.join(a.game, "assets"))
    if changed and a.check:
        sys.exit(f"animacao diferente do caminho em behaviors.lua: {', '.join(changed)} (python tools/clip_paths.py)")
    if changed:
        with open(lua, "w", encoding="utf-8", newline="") as f:
            f.write(new)
    print("caminhos:", f"{', '.join(changed)} refeitos" if changed else "iguais as animacoes")


if __name__ == "__main__":
    main()
