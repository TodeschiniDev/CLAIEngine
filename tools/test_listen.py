"""Tests of listen.py: waits, takes what was sent once, leaves the marks the editor reads."""
import os
import tempfile
import threading
import time

import listen

with tempfile.TemporaryDirectory() as t:
    assert listen.take(t) is None
    got = []
    job = threading.Thread(target=lambda: got.append(listen.listen(t, 0.05, 0.01)))
    job.start()
    mark = os.path.join(t, "listening")
    end = time.time() + 5
    while not os.path.exists(mark) and time.time() < end:
        time.sleep(0.01)
    assert os.path.exists(mark) and not got
    listen.write(os.path.join(t, "send.txt"), "estrada torta\nção")
    job.join(5)
    assert got == ["estrada torta\nção"] and not os.path.exists(mark) and listen.take(t) is None
    with open(os.path.join(t, "reply.txt"), encoding="utf-8") as f:
        assert f.read().startswith("recebido às ")
    assert os.path.exists(os.path.join(t, "sent_last.txt"))
    # not answered yet: no listening until --reply (it forgot once, 17/12/2026)
    assert listen.unanswered(t) == "estrada torta\nção"
    listen.write(os.path.join(t, "reply.txt"), "feito")
    assert listen.unanswered(t) is None
print("listen ok")
