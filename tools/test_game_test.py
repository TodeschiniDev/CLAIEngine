"""Tests of game_test.py (no game, no build): the twin folder, refusals."""
import os
import tempfile

import clip_paths
import game_test as g


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write(text)


def refused(f):
    try:
        f()
    except SystemExit as e:
        return str(e)
    raise AssertionError("devia recusar")


with tempfile.TemporaryDirectory() as t:
    game = os.path.join(t, "Jogo")
    for f in ("game/placed.lua", "game/roads/r.txt", "src/main.cpp", "tests/t.cpp", "CMakeLists.txt", "assets/a.fbx", "claiengine/third_party/lib.h", "claiengine/.downloads/x.h"):
        write(os.path.join(game, f), "a")
    motor = os.path.join(t, "motor")
    for side in (motor, os.path.join(game, "claiengine")):
        for part in g.SYNC:
            write(os.path.join(side, part) if part.endswith(".txt") else os.path.join(side, part, "same.x"), "s")
    write(os.path.join(motor, "engine/src/app/new.cpp"), "n")
    g.ROOT = motor
    if os.name != "nt":  # junctions are from Windows
        g.link = lambda a, b: None
    c = g.Cycle(game)
    owner = g.files_of(game)
    c.prepare(True)
    there = lambda f: os.path.exists(os.path.join(c.twin, f))
    assert c.twin == game + "-teste" and there("game/roads/r.txt") and there("claiengine/engine/src/app/new.cpp")
    assert c.prepare(True) == 0
    if os.name == "nt":
        assert there("assets/a.fbx") and there("claiengine/third_party/lib.h")
    # a test changes its own copy; the next one starts again from the owner's
    write(os.path.join(c.twin, "game/placed.lua"), "teste")
    write(os.path.join(c.twin, "game/novo.lua"), "teste")
    with open(os.path.join(game, "game/placed.lua")) as f:
        assert f.read() == "a"
    assert c.prepare(True) == 2 and not there("game/novo.lua")
    assert c.prepare(False) == 1 and not there("claiengine/engine/src/app/new.cpp")  # his engine, not the one being made
    assert g.files_of(game) == owner

    g.open_games = lambda: {42: "projetofob.exe"}
    assert "nao esta aberto" in refused(lambda: c.ask(["where player"]))  # his game is never asked
    # his game open: the install renames his exe and builds beside it, never asks him to close (owner, 17/12/2026)
    c.step_aside(True)  # never built: nothing to do
    release = os.path.join(game, "build", "Release")
    write(os.path.join(release, "jogo.exe"), "rodando")
    write(os.path.join(release, "jogo.velho1.exe"), "fechado")
    c.step_aside(True)
    assert sorted(os.listdir(release)) == ["jogo.velho1.exe"]
    with open(os.path.join(release, "jogo.velho1.exe")) as f:
        assert f.read() == "rodando"
    # the crossings' paths: only lines whose animation exists, only inside the block
    write(os.path.join(t, "assets", "a.fbx"), "")
    row = '  if kind == "%s" then return { 0, 0 } end  -- %s from 0.45\n'
    lua = row % ("out", "a.fbx") + "-- <clips>\n" + row % ("a", "a.fbx") + row % ("b", "b.fbx") + "-- </clips>\n"
    read = lambda model, begin: f"0, 0, 1, {begin}"
    new, changed = clip_paths.update(lua, os.path.join(t, "assets"), read)
    assert changed == ["a"] and new == lua.replace(row % ("b", "b.fbx"), "@").replace(
        "-- <clips>\n" + row % ("a", "a.fbx"), "-- <clips>\n" + (row % ("a", "a.fbx")).replace("0, 0", "0, 0, 1, 0.45")).replace("@", row % ("b", "b.fbx"))
    assert clip_paths.update(new, os.path.join(t, "assets"), read) == (new, [])
    # and where the piece falls in each: same block, its own lines
    half = '  if kind == "a" then return 0.5 end  -- city/Wall at 1.0 until 1.75 wall 3.45 0 1\n'
    both = new.replace("-- </clips>", half + "-- </clips>")
    write(os.path.join(t, "assets", "who.fbx"), "")
    asked = []
    find = lambda *args: asked.append(args[3:]) or "0.61"
    got, changed = clip_paths.update_middles(both, t, os.path.join(t, "assets", "who.fbx"), find)
    assert changed == ["a 0.5 -> 0.61"] and got == both.replace("0.5 end", "0.61 end")
    assert asked == [("0.45", "0, 0, 1, 0.45", "city/Wall", "1.0", "1.75", "3.45 0 1")], asked
    if os.name == "nt":  # the junctions first: only the links, never what they point to
        for part in g.LINKS:
            os.rmdir(os.path.join(c.twin, part))
print("game_test ok")
