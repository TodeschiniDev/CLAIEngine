"""Backup of what is not in git (art, sounds, originals) to OneDrive (docs/decisoes/ferramentas.md).

python tools/backup.py [--game ../ProjetoFOB] [--to FOLDER] [--dry]
  atual/            one copy of everything as it is now
  antigos/<date>/   what was changed or deleted since, as it was before (a deletion never reaches the only copy)
Code and maps are in GitHub. To restore: copy the folder back from atual/ (or antigos/<date>/).
"""
import argparse
import filecmp
import os
import shutil
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def files_of(folder):
    """{relative path: (size, date in whole seconds)}"""
    found = {}
    for base, _, names in os.walk(folder):
        for n in names:
            p = os.path.join(base, n)
            s = os.stat(p)
            found[os.path.relpath(p, folder).replace("\\", "/")] = (s.st_size, int(s.st_mtime))
    return found


def mirror(source, now, old, dry=False):
    """source -> now; what it replaces or no longer has goes to old. Returns (copied, kept aside, bytes copied)."""
    a, b = files_of(source), files_of(now) if os.path.isdir(now) else {}
    new = [f for f in a if f not in b or a[f][0] != b[f][0] or abs(a[f][1] - b[f][1]) > 2]
    aside = [f for f in b if f not in a or f in new]
    size = sum(a[f][0] for f in new)
    if dry:
        return len(new), len(aside), size
    for f in aside:
        to = os.path.join(old, f)
        os.makedirs(os.path.dirname(to), exist_ok=True)
        shutil.move(os.path.join(now, f), to)
    for f in new:
        x, y = os.path.join(source, f), os.path.join(now, f)
        os.makedirs(os.path.dirname(y), exist_ok=True)
        shutil.copy2(x, y)
        if not filecmp.cmp(x, y, shallow=False):
            sys.exit(f"erro: a copia saiu diferente: {f}")
    return len(new), len(aside), size


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--game", default=os.path.join(ROOT, "..", "ProjetoFOB"))
    p.add_argument("--to", default=os.path.join(os.environ.get("OneDrive", ""), "Backup_ProjetoFOB"))
    p.add_argument("--dry", action="store_true", help="only says what it would do")
    a = p.parse_args()
    if not os.path.isdir(os.path.dirname(os.path.abspath(a.to))) or not os.path.isabs(a.to):
        sys.exit("erro: pasta do OneDrive nao encontrada")
    sources = {"jogo_assets": os.path.join(a.game, "assets"), "jogo_game": os.path.join(a.game, "game"),
               "inbox": os.path.join(ROOT, "inbox")}
    for name, folder in sources.items():
        if not os.path.isdir(folder) or not files_of(folder):
            sys.exit(f"erro: {folder} nao existe ou esta vazia; nada foi copiado")
    day = time.strftime("%Y-%m-%d_%H%M%S")
    for name, folder in sources.items():
        n, o, size = mirror(folder, os.path.join(a.to, "atual", name), os.path.join(a.to, "antigos", day, name), a.dry)
        print(f"{name}: {n} copiados ({size / 1e6:.0f} MB), {o} versoes antigas guardadas")


if __name__ == "__main__":
    main()
