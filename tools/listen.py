"""Waits for the owner's "Enviar ao Claude" in the editor, prints what he sent and ends (which wakes Claude's chat).
His notes.txt, when changed since Claude last read it, comes with what he sends (17/12/2026: he expects them read,
but only when he sends: he may write and pause without wanting anything done yet).

python tools/listen.py [--game ../ProjetoFOB]    run it in the background, one at a time; again after each answer
python tools/listen.py --reply "text"            shown to him in the editor, under the button (Portuguese, short)
The editor shows "ouvindo" while game/planning/listening is fresh. A newer listener takes over; the old one ends quietly.
It will not listen while his last message has no --reply yet (owner, 17/12/2026: Claude forgot to answer in the editor).
"""
import argparse
import hashlib
import os
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BEAT = 5  # s; the editor takes 20 s without one as "not listening"
WORKING = "trabalhando nisso."
SEEN = os.path.join(tempfile.gettempdir(), "claie_notes_seen.txt")  # hash of the notes Claude has read


def notes_hash(folder):
    path = os.path.join(folder, "notes.txt")
    if not os.path.exists(path):
        return ""
    with open(path, "rb") as f:
        return hashlib.sha1(f.read()).hexdigest()


def notes_news(folder):
    """His notes, when they changed since Claude last read them (None: no news). Marks them read."""
    now = notes_hash(folder)
    old = open(SEEN, encoding="utf-8").read().strip() if os.path.exists(SEEN) else ""
    if not now or now == old:
        return None
    write(SEEN, now)
    with open(os.path.join(folder, "notes.txt"), encoding="utf-8") as f:
        return f.read()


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
    write(os.path.join(folder, "reply.txt"), time.strftime("recebido às %H:%M, " + WORKING))
    return text


def unanswered(folder):
    """His last message, when the editor still says "working on it" (no --reply since); else None."""
    try:
        with open(os.path.join(folder, "reply.txt"), encoding="utf-8") as f:
            if not f.read().endswith(WORKING):
                return None
        with open(os.path.join(folder, "sent_last.txt"), encoding="utf-8") as f:
            return f.read()
    except OSError:
        return None


def owner_of(mark):
    try:
        with open(mark, encoding="utf-8") as f:
            return f.read().strip()
    except OSError:
        return ""


def listen(folder, beat=BEAT, look=0.5):
    """Until he sends something (text), or a newer listener took over (None). The newest always wins (owner,
    17/12/2026): a new chat takes the button without him archiving the old one."""
    mark, me = os.path.join(folder, "listening"), str(os.getpid())
    write(mark, me)
    last = time.time()
    try:
        while True:
            if owner_of(mark) not in (me, ""):
                return None
            if (text := take(folder)) is not None:
                return text
            if time.time() - last >= beat:
                write(mark, me)
                last = time.time()
            time.sleep(look)
    finally:
        if owner_of(mark) == me:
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
    if (old := unanswered(folder)) is not None:
        print("FALTA RESPONDER NO EDITOR a mensagem do dono:\n" + old.strip()[:300] +
              '\nResponda: python tools/listen.py --reply "curto, em portugues"; depois ligue o ouvinte de novo.')
        sys.exit(1)
    if (sent := listen(folder)) is None:
        return print("Outro chat assumiu o botao Enviar ao Claude. NAO reinicie o ouvinte neste chat; so se o dono voltar a falar aqui.")
    print("O dono enviou pelo editor:\n" + sent)
    problems = os.path.join(a.game, "game", "recordings")  # matches he recorded to show Claude (recorded_test.h)
    since = float(open(SEEN + ".problems").read()) if os.path.exists(SEEN + ".problems") else 0.0
    if os.path.isdir(problems):
        for name in sorted(os.listdir(problems)):
            if os.path.getmtime(os.path.join(problems, name)) > since:
                print(f"Gravacao do dono: {name[:-4]} (edit follow {name[:-4]} no gemeo; {os.path.join(problems, name)})")
    write(SEEN + ".problems", str(time.time()))
    if (notes := notes_news(folder)) is not None:
        print("Anotações do dono (novas ou mudadas; " + os.path.join(folder, "notes.txt") + "):\n" + notes)
    texts = os.path.join(folder, "texts.txt")  # the panels' texts he changed (Ctrl+click): to move into the code
    if os.path.exists(texts):
        with open(texts, encoding="utf-8") as f:
            n = sum(line.startswith("> ") for line in f)
        if n:
            print(f"Textos do editor trocados: {n} em {texts}")


if __name__ == "__main__":
    main()
