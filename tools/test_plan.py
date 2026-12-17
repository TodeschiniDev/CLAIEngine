"""Which game tests a change needs, and runs them in parallel (owner, 17/12/2026: efficient, still safe).

Areas from ProjetoFOB/tests/areas.txt: what changed since the game's last commit (its files, and the engine between
the commit the game is on and the one being installed). All of them: the first run of the day, or a file no rule names.
python tools/test_plan.py [--engine COMMIT] [--all]   prints the plan; run_tests() is what game_test.py calls.
"""
import argparse
import datetime
import fnmatch
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = os.path.join(ROOT, "..", "ProjetoFOB")
FULL = os.path.join(tempfile.gettempdir(), "claie_full_tests.txt")  # day of the last full run that passed
# Parallel groups, about the same seconds each (measured 17/12/2026: movimento 36, mapas 25, soldados 10, luz 10...).
GROUPS = [["movimento"], ["mapas"], ["soldados", "luz"], ["tiro", "predios", "muros", "gravados"]]


def git(folder, *args):
    r = subprocess.run(["git", "-C", folder, *args], capture_output=True, text=True, errors="replace")
    return [x for x in r.stdout.splitlines() if x.strip()]


def changed(game, engine="work", extra=()):
    """Files changed since the game's last commit. engine: "work" (this engine folder as it is), a commit (pin), or
    None (the game keeps its engine). extra: overlay files (game_test.py up --over)."""
    files = [x[3:].strip('"') for x in git(game, "status", "--porcelain") if not x[3:].startswith("claiengine")]
    pinned = git(game, "ls-tree", "HEAD", "claiengine")[0].split()[2]
    if engine == "work":
        files += ["claiengine/" + x for x in git(ROOT, "diff", "--name-only", pinned)]
        files += ["claiengine/" + x[3:].strip('"') for x in git(ROOT, "status", "--porcelain") if x.startswith("??")]
    elif engine:
        files += ["claiengine/" + x for x in git(ROOT, "diff", "--name-only", pinned, engine)]
    return sorted(set(files) | set(extra))


def rules(game):
    out = []
    with open(os.path.join(game, "tests", "areas.txt"), encoding="utf-8") as f:
        for line in f:
            if line.strip() and not line.startswith("#"):
                pattern, *areas = line.split()
                out.append((pattern, areas))
    return out


def plan(game=GAME, engine="work", everything=False, extra=()):
    """(areas or None = all, why)."""
    if everything:
        return None, "pedido"
    if not os.path.exists(FULL) or open(FULL).read().strip() != datetime.date.today().isoformat():
        return None, "primeira rodada do dia"
    areas, table = set(), rules(game)
    for f in changed(game, engine, extra):
        hit = next((a for p, a in table if fnmatch.fnmatch(f, p)), ["tudo"])
        if "tudo" in hit:
            return None, f"{f} mexe em tudo"
        areas.update(a for a in hit if a != "nenhum")
    return sorted(areas), "mudou: " + (", ".join(sorted(areas)) or "nada que os testes do jogo vejam")


def run_tests(folder, areas):
    """Runs tests.exe in parallel groups (areas None = all), "base" in the first. Returns (ok, one line or the failures)."""
    exe = os.path.join(folder, "build", "Release", "tests.exe")
    groups = [list(g) for g in GROUPS] if areas is None else [[a] for a in areas]
    groups = groups or [[]]
    groups[0].insert(0, "base")
    planned = ",".join(a for g in groups for a in g)
    with ThreadPoolExecutor(len(groups)) as pool:
        results = list(pool.map(lambda g: subprocess.run([exe, "--areas", ",".join(g), "--planned", planned], cwd=folder, capture_output=True, text=True, errors="replace"), groups))
    total, problems = 0, []
    for g, r in zip(groups, results):
        out = r.stdout.strip().splitlines()
        last = out[-1] if out else "sem saida"
        n = [int(w) for w in last.split() if w.isdigit()]
        if last.endswith(" ok") and n:
            total += n[0]
        else:
            problems += [x for x in out if x.startswith("FALHOU")] or [f"{','.join(g)}: {last}"]
    return not problems, (f"{total} ok" if not problems else "\n".join(problems))


def passed_full():
    with open(FULL, "w") as f:
        f.write(datetime.date.today().isoformat())


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--engine")
    p.add_argument("--all", action="store_true")
    a = p.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    areas, why = plan(engine=a.engine or "work", everything=a.all)
    print("todos" if areas is None else ", ".join(areas) or "so a base", "|", why)
