"""Claude's game test cycle, the same way every time (docs/decisoes/ferramentas-de-teste.md).

python tools/game_test.py [--game ../ProjetoFOB] <command>
  up [--no-engine] [--map valley]   refuse if a game is open; copy game/; engine files -> submodule; build; tests; open on port 7788, on the lab map when the game has one
  ask "<line>" ...   questions to that game only (its process is checked first)
  down [--keep]      close it; say which files of game/ changed since the copy. Opened on the lab: the lab and
                     tuning.lua go back to the copy (--keep: they stay)
  status             what is open, where the copy is
  pin <commit>       submodule exactly at a pushed engine commit (throws away files copied by 'up')
Copies stay in <game>/.copias_teste (last 20). On any other map nothing is restored by itself: what was tested stays for the owner.
"""
import argparse
import csv
import filecmp
import json
import os
import shutil
import socket
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT = 7788  # the owner's game uses 7777
KEEP = 20
LAB = "lab"  # the map to change at will (game/maps/lab)
CMAKE = (r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions"
         r"\Microsoft\CMake\CMake\bin\cmake.exe")
GAMES = {"projetofob.exe", "p5world.exe"}  # two games on the same files overwrite each other's edits
SYNC = ["engine/src", "engine/shaders", "engine/CMakeLists.txt"]


def open_games():
    """{pid: exe} of every game running now."""
    out = subprocess.run(["tasklist", "/fo", "csv", "/nh"], capture_output=True, text=True, errors="replace").stdout
    return {int(r[1]): r[0] for r in csv.reader(out.splitlines()) if len(r) > 1 and r[0].lower() in GAMES}


def question(line, timeout=30):
    with socket.create_connection(("127.0.0.1", PORT), timeout=timeout) as s:
        s.sendall(line.encode() + b"\n")
        return s.makefile(encoding="utf-8", errors="replace").readline().rstrip()


def files_of(folder):
    found = set()
    for base, _, names in os.walk(folder):
        found.update(os.path.relpath(os.path.join(base, n), folder).replace("\\", "/") for n in names)
    return found


def changes(old, new):
    """What differs from 'old' to 'new': ['+ added', '- removed', '* changed']."""
    a, b = files_of(old), files_of(new)
    same = lambda f: filecmp.cmp(os.path.join(old, f), os.path.join(new, f), shallow=False)
    return sorted([f"+ {f}" for f in b - a] + [f"- {f}" for f in a - b] + [f"* {f}" for f in a & b if not same(f)],
                  key=lambda x: x[2:])


def backup(game, folder):
    """Whole game/ to a new dated folder, checked; only then the oldest copies go."""
    os.makedirs(folder, exist_ok=True)
    to = os.path.join(folder, time.strftime("%Y%m%d-%H%M%S"))
    shutil.copytree(os.path.join(game, "game"), to)
    if changes(os.path.join(game, "game"), to):
        sys.exit("erro: a copia saiu diferente de game/; nada foi aberto")
    dated = [d for d in sorted(os.listdir(folder)) if len(d) == 15 and d.replace("-", "").isdigit()]
    for d in dated[:-KEEP]:
        shutil.rmtree(os.path.join(folder, d))
    return to


def put_back(copy, game):
    """The lab and the tuning as they were in the copy (the lab's knobs write in the tuning all maps share)."""
    lab = os.path.join(game, "maps", LAB)
    done = [f for f in changes(copy, game) if f[2:] == "tuning.lua" or f[2:].startswith(f"maps/{LAB}/")]
    shutil.rmtree(lab, ignore_errors=True)
    if os.path.isdir(os.path.join(copy, "maps", LAB)):
        shutil.copytree(os.path.join(copy, "maps", LAB), lab)
    if os.path.exists(os.path.join(copy, "tuning.lua")):
        shutil.copy2(os.path.join(copy, "tuning.lua"), os.path.join(game, "tuning.lua"))
    return done


def sync_engine(source, target):
    """Engine files of this working tree into the game's submodule; same content = untouched (no rebuild)."""
    changed = 0
    for part in SYNC:
        a, b = os.path.join(source, part), os.path.join(target, part)
        if os.path.isfile(a):
            pairs, extra = [(a, b)], []
        else:
            names = files_of(a)
            pairs = [(os.path.join(a, n), os.path.join(b, n)) for n in names]
            extra = [os.path.join(b, n) for n in files_of(b) - names]
        for x, y in pairs:
            if not os.path.exists(y) or not filecmp.cmp(x, y, shallow=False):
                os.makedirs(os.path.dirname(y), exist_ok=True)
                shutil.copyfile(x, y)  # date of now: the compiler sees it
                changed += 1
        for y in extra:
            os.remove(y)
            changed += 1
    return changed


def run(args, log, cwd):
    with open(log, "w", encoding="utf-8", errors="replace") as f:
        return subprocess.run(args, cwd=cwd, stdout=f, stderr=subprocess.STDOUT).returncode


class Cycle:
    def __init__(self, game):
        self.game = os.path.abspath(game)
        self.copies = os.path.join(self.game, ".copias_teste")
        self.state_file = os.path.join(self.copies, "estado.json")
        self.exe = os.path.join(self.game, "build", "Release", os.path.basename(self.game).lower() + ".exe")
        if not os.path.isdir(os.path.join(self.game, "game")):
            sys.exit(f"erro: {self.game} nao e a pasta de um jogo")

    def state(self):
        if not os.path.exists(self.state_file):
            return {}
        with open(self.state_file, encoding="utf-8") as f:
            return json.load(f)

    def mine(self):
        """The process of the game opened by 'up', if it is the one answering."""
        pid = self.state().get("pid")
        if pid not in open_games():
            return None
        try:
            return pid if question("who", 5) == f"pid {pid}" else None
        except OSError:
            return None

    def up(self, with_engine, map_name=None):
        if not map_name and os.path.isdir(os.path.join(self.game, "game", "maps", LAB)):
            map_name = LAB
        if games := open_games():
            whose = "meu, use down" if self.state().get("pid") in games else "do dono: pedir para fechar"
            sys.exit(f"recusado, jogo aberto: {games} ({whose})")
        copy = backup(self.game, self.copies)
        copied = sync_engine(ROOT, os.path.join(self.game, "claiengine")) if with_engine else 0
        clips = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "clip_paths.py"), "--game", self.game, "--check"],
                               capture_output=True, text=True, errors="replace")
        if clips.returncode:
            sys.exit(clips.stderr.strip()[-400:])
        log = os.path.join(self.game, "build.log")
        if run([CMAKE, "--build", "build", "--config", "Release", "--parallel"], log, self.game):
            with open(log, encoding="utf-8", errors="replace") as f:
                sys.exit("\n".join([x.strip() for x in f if "error" in x.lower()][:15]) or f"nao compilou: {log}")
        tests = subprocess.run([os.path.join(self.game, "build", "Release", "tests.exe")], cwd=self.game,
                               capture_output=True, text=True, errors="replace")
        print(f"copia {os.path.basename(copy)}; engine: {copied} arquivos; testes: {tests.stdout.strip()[-1500:]}")
        if tests.returncode:
            sys.exit("testes falharam: jogo nao aberto")
        if games := open_games():  # the build takes minutes: the owner may have opened his
            sys.exit(f"recusado, jogo aberto durante a compilacao: {games}")
        with open(os.path.join(self.game, "build", "jogo_teste.log"), "w") as out:
            p = subprocess.Popen([self.exe, "--port", str(PORT)] + (["--map", map_name] if map_name else []), cwd=self.game, stdin=subprocess.DEVNULL,
                                 stdout=out, stderr=subprocess.STDOUT)
        with open(self.state_file, "w", encoding="utf-8") as f:
            json.dump({"pid": p.pid, "copy": copy, "map": map_name}, f)
        for _ in range(120):
            if p.poll() is not None:
                with open(os.path.join(self.game, "build", "jogo_teste.log"), errors="replace") as f:
                    sys.exit("o jogo fechou ao abrir: " + f.read()[-800:])
            if self.mine():
                return print(f"aberto: pid {p.pid}, porta {PORT}, mapa {map_name or 'do jogo'}")
            time.sleep(0.5)
        sys.exit(f"o jogo abriu (pid {p.pid}) mas nao responde")

    def ask(self, lines):
        if not self.mine():
            sys.exit("recusado: o jogo de teste nao esta aberto (use up)")
        for line in lines:
            print(question(line))

    def down(self, keep=False):
        state = self.state()
        pid = self.mine()
        if pid:
            question("quit")
            for _ in range(40):
                if pid not in open_games():
                    break
                time.sleep(0.25)
            else:
                sys.exit(f"pedi para fechar, mas o pid {pid} continua aberto")
        elif state.get("pid") in open_games():
            sys.exit(f"pid {state['pid']} aberto e sem responder; confira antes de fechar")
        print("fechado" if pid else "ja estava fechado")
        if pid and not keep and state.get("map") == LAB and os.path.isdir(state.get("copy", "")):
            if back := put_back(state["copy"], os.path.join(self.game, "game")):
                print(f"mapa de testes e ajustes como antes ({len(back)} arquivos)")
        if os.path.isdir(state.get("copy", "")):
            found = changes(state["copy"], os.path.join(self.game, "game"))
            print("game/ igual a copia" if not found else f"game/ mudou desde a copia {state['copy']}:")
            whole = {}  # a saved version of a map: one line, not its 40 files
            for f in found:
                key = "/".join(f.split("/")[:4]) if "/versions/" in f else f
                whole[key] = whole.get(key, 0) + 1
            print("\n".join(k + (f" ({n} arquivos)" if n > 1 else "") for k, n in whole.items()))

    def status(self):
        print(f"abertos: {open_games() or 'nenhum'}; de teste: {self.mine() or 'nao'}; copia: {self.state().get('copy')}")

    def pin(self, commit):
        if games := open_games():
            sys.exit(f"recusado, jogo aberto: {games}")
        sub = os.path.join(self.game, "claiengine")
        git = lambda *a: subprocess.run(["git", "-C", sub, *a], check=True, capture_output=True, text=True).stdout.strip()
        git("fetch", "origin")
        if not git("branch", "-r", "--contains", commit):
            sys.exit("erro: esse commit nao foi enviado ao GitHub")
        git("checkout", "--force", "--detach", commit)
        git("clean", "-fdq", "engine/src", "engine/shaders")
        print("engine do jogo em", git("log", "-1", "--format=%h %s")[:80], "|", git("status", "--short") or "limpa")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--game", default=os.path.join(ROOT, "..", "ProjetoFOB"))
    sub = p.add_subparsers(dest="command", required=True)
    up = sub.add_parser("up")
    up.add_argument("--no-engine", action="store_true")
    up.add_argument("--map")
    sub.add_parser("ask").add_argument("lines", nargs="+")
    sub.add_parser("down").add_argument("--keep", action="store_true")
    sub.add_parser("status")
    sub.add_parser("pin").add_argument("commit")
    a = p.parse_args()
    c = Cycle(a.game)
    if a.command == "up":
        c.up(not a.no_engine, a.map)
    elif a.command == "ask":
        c.ask(a.lines)
    elif a.command == "down":
        c.down(a.keep)
    elif a.command == "pin":
        c.pin(a.commit)
    else:
        getattr(c, a.command)()


if __name__ == "__main__":
    main()
