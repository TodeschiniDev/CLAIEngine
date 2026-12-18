"""Claude's game test cycle, the same way every time (docs/decisoes/ferramentas-de-teste.md).

python tools/game_test.py [--game ../ProjetoFOB] <command>
  up [--no-engine] [--map valley] [--over FOLDER]   the twin folder (<game>-teste) = the owner's game as it is now + the engine of this
                     working tree (--no-engine: his submodule's); build; tests; open on port 7788, on the lab map when there is one
  ask "<line>" ...   questions to that game only (its process is checked first)
  down               close it
  maps               opens every map of the game in the twin, one by one (after "down"): run before every pin
  status             what is open
  pin <commit>       the owner's folder: submodule exactly at a pushed engine commit, build, tests. His game must be closed
The owner keeps working with his game open: nothing of his is written by a test. What a test changes is gone at the next 'up'.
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

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tempo  # noqa: E402  (each command notes how long it took)
import test_plan  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT = 7788  # the owner's game uses 7777
LAB = "lab"  # the map to change at will (game/maps/lab)
CMAKE = (r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions"
         r"\Microsoft\CMake\CMake\bin\cmake.exe")
GAMES = {"projetofob.exe", "p5world.exe"}
LINKS = ["assets", "claiengine/third_party", "claiengine/.downloads"]  # big and only read: the twin sees the owner's through a junction
COPIED = ["src", "tests", "CMakeLists.txt", "game"]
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


def mirror(source, target, parts):
    """These files and folders the same in the target; same content = untouched (no rebuild)."""
    changed = 0
    for part in parts:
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


def link(source, target):
    if os.path.isdir(source) and not os.path.exists(target):
        os.makedirs(os.path.dirname(target), exist_ok=True)
        subprocess.run(["cmd", "/c", "mklink", "/J", os.path.normpath(target), os.path.normpath(source)], check=True, capture_output=True)


def run(args, log, cwd):
    with open(log, "w", encoding="utf-8", errors="replace") as f:
        return subprocess.run(args, cwd=cwd, stdout=f, stderr=subprocess.STDOUT).returncode


def build(folder, engine="work", extra=()):
    """Compiles and runs the tests of a game folder (only the areas the change can break: test_plan.py); stops the
    script when something is wrong."""
    log = os.path.join(folder, "build.log")
    made = os.path.exists(os.path.join(folder, "build", "ALL_BUILD.vcxproj")) or run([CMAKE, "-S", ".", "-B", "build"], log, folder) == 0
    if not made or run([CMAKE, "--build", "build", "--config", "Release", "--parallel"], log, folder):
        with open(log, encoding="utf-8", errors="replace") as f:
            sys.exit("\n".join([x.strip() for x in f if "error" in x.lower()][:15]) or f"nao compilou: {log}")
    areas, why = test_plan.plan(engine=engine, extra=extra)
    ok, said = test_plan.run_tests(folder, areas)
    print("testes do jogo:", said[-1500:], f"({'todos' if areas is None else ', '.join(['base'] + areas)}: {why})")
    if not ok:
        sys.exit("testes falharam")
    if areas is None:
        test_plan.passed_full()


class Cycle:
    def __init__(self, game):
        self.game = os.path.abspath(game)
        self.twin = self.game + "-teste"
        self.state_file = os.path.join(self.twin, "estado.json")
        self.exe = os.path.join(self.twin, "build", "Release", os.path.basename(self.game).lower() + ".exe")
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

    def prepare(self, with_engine):
        """The twin = the owner's game as it is now. Returns how many files changed."""
        changed = mirror(self.game, self.twin, COPIED)
        engine = ROOT if with_engine else os.path.join(self.game, "claiengine")
        changed += mirror(engine, os.path.join(self.twin, "claiengine"), SYNC)
        for part in LINKS:
            link(os.path.join(self.game, part), os.path.join(self.twin, part))
        return changed

    def up(self, with_engine, map_name=None, over=None):
        if self.mine():
            sys.exit("recusado: o jogo de teste ja esta aberto (use down)")
        if not map_name and os.path.isdir(os.path.join(self.game, "game", "maps", LAB)):
            map_name = LAB
        changed = self.prepare(with_engine)
        if over:
            shutil.copytree(over, self.twin, dirs_exist_ok=True)
        clips = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "clip_paths.py"), "--game", self.twin, "--check"],
                               capture_output=True, text=True, errors="replace")
        if clips.returncode:
            sys.exit(clips.stderr.strip()[-400:])
        print(f"pasta de teste: {changed} arquivos mudados")
        extra = [os.path.relpath(os.path.join(d, f), over).replace(os.sep, "/") for d, _, fs in os.walk(over) for f in fs] if over else []
        build(self.twin, "work" if with_engine else None, extra)
        self.open(map_name)

    def open(self, map_name):
        log = os.path.join(self.twin, "build", "jogo_teste.log")
        with open(log, "w") as out:
            p = subprocess.Popen([self.exe, "--port", str(PORT)] + (["--map", map_name] if map_name else []), cwd=self.twin, stdin=subprocess.DEVNULL,
                                 stdout=out, stderr=subprocess.STDOUT)
        with open(self.state_file, "w", encoding="utf-8") as f:
            json.dump({"pid": p.pid}, f)
        for _ in range(120):
            if p.poll() is not None:
                with open(log, errors="replace") as f:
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

    def down(self):
        pid = self.mine()
        if not pid:
            if self.state().get("pid") in open_games():
                sys.exit(f"pid {self.state()['pid']} aberto e sem responder; confira antes de fechar")
            return print("ja estava fechado")
        question("quit")
        for _ in range(40):
            if pid not in open_games():
                return print("fechado")
            time.sleep(0.25)
        sys.exit(f"pedi para fechar, mas o pid {pid} continua aberto")

    def maps(self):
        if self.mine():
            sys.exit("recusado: feche antes (down)")
        for name in sorted(os.listdir(os.path.join(self.twin, "game", "maps"))):
            if not os.path.isfile(os.path.join(self.twin, "game", "maps", name, "map.lua")):
                continue
            self.open(name)
            time.sleep(3)  # some pictures drawn
            if not self.mine():
                with open(os.path.join(self.twin, "build", "jogo_teste.log"), errors="replace") as f:
                    sys.exit(f"o mapa {name} fechou o jogo: " + f.read()[-300:])
            self.down()

    def status(self):
        mine = self.mine()
        print(f"de teste: {mine or 'nao'}; do dono: {[p for p in open_games() if p != mine] or 'nenhum'}")

    def step_aside(self, running, root=None):
        """His game may stay open (owner, 17/12/2026): a running exe can't be overwritten but can be renamed, so the
        build writes a new one beside it and his next open is the new version. Old ones go when no longer running."""
        folder = os.path.join(root or self.game, "build", "Release")
        name = os.path.basename(self.exe)[:-4]
        if not os.path.isdir(folder):
            return  # never built: nothing to step aside
        for old in [f for f in os.listdir(folder) if f.startswith(name + ".velho")]:
            try:
                os.remove(os.path.join(folder, old))
            except OSError:
                pass  # still open
        exe = os.path.join(folder, name + ".exe")
        if running and os.path.exists(exe):
            n = 1
            while os.path.exists(os.path.join(folder, f"{name}.velho{n}.exe")):
                n += 1
            os.rename(exe, os.path.join(folder, f"{name}.velho{n}.exe"))
            print("jogo do dono aberto: a versao nova vale na proxima vez que ele abrir")

    def pin(self, commit):
        mine = self.mine()
        self.step_aside(bool([p for p in open_games() if p != mine]))
        sub = os.path.join(self.game, "claiengine")
        git = lambda *a: subprocess.run(["git", "-C", sub, *a], check=True, capture_output=True, text=True).stdout.strip()
        git("fetch", "origin")
        if not git("branch", "-r", "--contains", commit):
            sys.exit("erro: esse commit nao foi enviado ao GitHub")
        git("checkout", "--force", "--detach", commit)
        git("clean", "-fdq", "engine/src", "engine/shaders")
        print("engine do jogo em", git("log", "-1", "--format=%h %s")[:80], "|", git("status", "--short") or "limpa")
        build(self.game, commit)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--game", default=os.path.join(ROOT, "..", "ProjetoFOB"))
    sub = p.add_subparsers(dest="command", required=True)
    up = sub.add_parser("up")
    up.add_argument("--no-engine", action="store_true")
    up.add_argument("--map")
    up.add_argument("--over", help="a folder copied over the twin: changes to the game not in the owner's folder yet")
    sub.add_parser("ask").add_argument("lines", nargs="+")
    sub.add_parser("down")
    sub.add_parser("maps")
    sub.add_parser("status")
    sub.add_parser("pin").add_argument("commit")
    a = p.parse_args()
    c = Cycle(a.game)
    names = {"up": "jogo de teste: preparar e abrir", "ask": "jogo de teste: perguntas e fotos", "down": "jogo de teste: fechar",
             "maps": "abrir todos os mapas", "status": "jogo de teste: estado", "pin": "instalar no jogo do dono"}
    with tempo.medir(names[a.command]):
        dispatch(c, a)


def dispatch(c, a):
    if a.command == "up":
        c.up(not a.no_engine, a.map, a.over)
    elif a.command == "ask":
        c.ask(a.lines)
    elif a.command == "pin":
        c.pin(a.commit)
    else:
        getattr(c, a.command)()


if __name__ == "__main__":
    main()
