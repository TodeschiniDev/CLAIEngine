"""Waits for the owner's "Enviar ao Claude" in the editor, prints what he sent and ends (which wakes Claude's chat).

python tools/listen.py [--game ../ProjetoFOB]    run it in the background, one at a time; again after each answer
python tools/listen.py --reply "text"            shown to him in the editor, under the button (Portuguese, short)
The editor shows "ouvindo" while game/planning/listening is fresh.
"""
import argparse
import os
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BEAT = 5  # s; the editor takes 20 s without one as "not listening"


def write(path, text):
    with open(path + ".new", "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    os.replace(path + ".new", path)


def take(folder):
    """What he sent (None: nothing), taken out of the way; kept as sent_last.txt."""
    path = os.path.join(folder, "send.txt")
    if not os.path.exists(path):
        return None
    with open(path, encoding="utf-8") as f:
        text = f.read()
    os.replace(path, os.path.join(folder, "sent_last.txt"))
    write(os.path.join(folder, "reply.txt"), time.strftime("recebido às %H:%M, trabalhando nisso."))
    return text


def listen(folder, beat=BEAT, look=0.5):
    """Until he sends something."""
    mark, last = os.path.join(folder, "listening"), 0.0
    try:
        while True:
            if (text := take(folder)) is not None:
                return text
            if time.time() - last >= beat:
                write(mark, str(os.getpid()))
                last = time.time()
            time.sleep(look)
    finally:
        if os.path.exists(mark):
            os.remove(mark)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--game", default=os.path.join(ROOT, "..", "ProjetoFOB"))
    p.add_argument("--reply")
    a = p.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    folder = os.path.join(a.game, "game", "planning")
    os.makedirs(folder, exist_ok=True)
    if a.reply:
        return write(os.path.join(folder, "reply.txt"), a.reply)
    mark = os.path.join(folder, "listening")
    if os.path.exists(mark) and time.time() - os.path.getmtime(mark) < 4 * BEAT:
        sys.exit("ja ha um ouvindo")
    print("O dono enviou pelo editor:\n" + listen(folder))
    texts = os.path.join(folder, "texts.txt")  # the panels' texts he changed (Ctrl+click): to move into the code
    if os.path.exists(texts):
        with open(texts, encoding="utf-8") as f:
            n = sum(line.startswith("> ") for line in f)
        if n:
            print(f"Textos do editor trocados: {n} em {texts}")


if __name__ == "__main__":
    main()
