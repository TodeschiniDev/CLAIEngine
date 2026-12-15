"""Tests of game_test.py (no game, no build): copies, engine sync, refusals."""
import os
import shutil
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
    write(os.path.join(game, "game", "placed.lua"), "a")
    write(os.path.join(game, "game", "roads", "r.txt"), "1")
    c = g.Cycle(game)
    for day in range(10, 10 + g.KEEP + 2):
        os.makedirs(os.path.join(c.copies, f"202601{day}-000000"))
    write(os.path.join(c.copies, "outra", "x"), "fica")
    copy = g.backup(game, c.copies)
    assert g.changes(copy, os.path.join(game, "game")) == []
    left = os.listdir(c.copies)
    assert len(left) == g.KEEP + 1 and "outra" in left and os.path.basename(copy) in left
    write(os.path.join(game, "game", "placed.lua"), "b")
    write(os.path.join(game, "game", "novo.lua"), "n")
    os.remove(os.path.join(game, "game", "roads", "r.txt"))
    assert g.changes(copy, os.path.join(game, "game")) == ["+ novo.lua", "* placed.lua", "- roads/r.txt"]

    inside = os.path.join(game, "game")
    for f in ("maps/lab/placed.lua", "maps/valley/placed.lua", "tuning.lua"):
        write(os.path.join(inside, f), "antes")
    copy = os.path.join(t, "copia")
    shutil.copytree(inside, copy)
    for f in ("maps/lab/placed.lua", "maps/lab/roads/x.road", "maps/valley/placed.lua", "tuning.lua"):
        write(os.path.join(inside, f), "depois")
    assert len(g.put_back(copy, inside)) == 3
    assert g.changes(copy, inside) == ["* maps/valley/placed.lua"]  # only the lab and the tuning go back

    a, b = os.path.join(t, "motor"), os.path.join(t, "sub")
    for part in g.SYNC:
        for side in (a, b):
            write(os.path.join(side, part) if part.endswith(".txt") else os.path.join(side, part, "same.x"), "s")
    write(os.path.join(a, "engine/src/app/new.cpp"), "n")
    write(os.path.join(b, "engine/src/old.cpp"), "o")
    assert g.sync_engine(a, b) == 2 and g.sync_engine(a, b) == 0
    assert not os.path.exists(os.path.join(b, "engine/src/old.cpp"))

    g.open_games = lambda: {42: "projetofob.exe"}
    before = len(os.listdir(c.copies))
    assert "do dono" in refused(lambda: c.up(True)) and len(os.listdir(c.copies)) == before
    assert "recusado" in refused(lambda: c.ask(["where player"]))  # his game is never asked
    assert "recusado" in refused(lambda: c.pin("abc"))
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
print("game_test ok")
