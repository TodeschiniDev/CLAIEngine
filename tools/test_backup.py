"""python tools/test_backup.py: the backup never loses an old version."""
import os
import tempfile

from backup import files_of, mirror


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write(text)


with tempfile.TemporaryDirectory() as t:
    s, now, old = (os.path.join(t, n) for n in ("s", "now", "old"))
    write(f"{s}/a/x.txt", "one")
    write(f"{s}/y.txt", "y")
    assert mirror(s, now, old, dry=True)[:2] == (2, 0) and not os.path.exists(now)
    assert mirror(s, now, old)[:2] == (2, 0)
    assert mirror(s, now, old)[:2] == (0, 0)
    write(f"{s}/a/x.txt", "other")
    os.remove(f"{s}/y.txt")
    assert mirror(s, now, old)[:2] == (1, 2)
    assert set(files_of(now)) == {"a/x.txt"} and set(files_of(old)) == {"a/x.txt", "y.txt"}
    assert open(f"{old}/a/x.txt").read() == "one" and open(f"{now}/a/x.txt").read() == "other"
print("backup ok")
