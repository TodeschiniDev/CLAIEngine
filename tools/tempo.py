"""How long each activity of a task took (owner, 18/12/2026: to see what costs the most time). The tools note their own time
(game_test.py, metrics.py; a build through 'rodar'); the rest of the task = reading, writing, thinking. Log: tempos/registro.txt
(outside git), one line each: date, activity, seconds.

python tools/tempo.py inicio "<tarefa>"        a task starts
python tools/tempo.py rodar "<atividade>" -- <command ...>   runs it, notes its time, returns its exit code
python tools/tempo.py fim                      the task's summary (Portuguese, for the report), since the last inicio
A task starts when the owner sent his message (newest Claude Code transcript of this folder), not at 'inicio': the
thinking before the first step counts too (owner 18/12/2026, a 6 min task read as 5).
"""
import contextlib
import datetime
import glob
import json
import os
import subprocess
import sys
import time

LOG = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "tempos", "registro.txt")


def owner_message_time():
    """When the owner's last message arrived (local time), or None. Claude Code keeps the chat in
    ~/.claude/projects/<folder with : \\ / as ->/<id>.jsonl; tool results and notes are 'user' lines too, skipped."""
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    folder = os.path.join(os.path.expanduser("~"), ".claude", "projects", "".join("-" if c in ":\\/" else c for c in root))
    files = sorted(glob.glob(os.path.join(folder, "*.jsonl")), key=os.path.getmtime)
    if not files:
        return None
    last = None
    try:
        with open(files[-1], encoding="utf-8") as f:
            for line in f:
                try:
                    d = json.loads(line)
                except ValueError:
                    continue
                if d.get("type") != "user" or d.get("isMeta") or "timestamp" not in d:
                    continue
                c = d.get("message", {}).get("content")
                text = c if isinstance(c, str) else " ".join(x.get("text", "") for x in c or [] if x.get("type") == "text")
                if isinstance(c, list) and not any(x.get("type") in ("text", "image") for x in c):
                    continue  # a tool's result
                if text.startswith(("This session is being continued", "<")):
                    continue  # summary after a long chat, app notes
                last = d["timestamp"]
    except OSError:
        return None
    if not last:
        return None
    when = datetime.datetime.fromisoformat(last.replace("Z", "+00:00")).astimezone().replace(tzinfo=None)
    return when if datetime.datetime.now() - when < datetime.timedelta(hours=12) else None


def anotar(atividade, segundos, quando=None):
    try:
        os.makedirs(os.path.dirname(LOG), exist_ok=True)
        with open(LOG, "a", encoding="utf-8", newline="\n") as f:
            f.write(f"{quando or datetime.datetime.now():%Y-%m-%d %H:%M:%S}\t{atividade}\t{segundos:.0f}\n")
    except OSError:
        pass  # never stops the tool that measures


@contextlib.contextmanager
def medir(atividade):
    began = time.monotonic()
    try:
        yield
    finally:
        anotar(atividade, time.monotonic() - began)


def minutos(s):
    s = int(round(s))
    return f"{s // 3600}h{s % 3600 // 60:02d}" if s >= 3600 else f"{s // 60} min" if s >= 60 else f"{s} s"


def fim():
    try:
        lines = open(LOG, encoding="utf-8").read().splitlines()
    except OSError:
        return "sem registro de tempo"
    start = max((i for i, l in enumerate(lines) if "\t#inicio\t" in l), default=None)
    if start is None:
        return "sem inicio de tarefa"
    when, _, task = lines[start].split("\t")
    began = datetime.datetime.strptime(when, "%Y-%m-%d %H:%M:%S")
    total = (datetime.datetime.now() - began).total_seconds()
    sums, counts = {}, {}
    for l in lines[start + 1:]:
        parts = l.split("\t")
        if len(parts) == 3 and not parts[1].startswith("#"):
            sums[parts[1]] = sums.get(parts[1], 0) + float(parts[2])
            counts[parts[1]] = counts.get(parts[1], 0) + 1
    measured = sum(sums.values())
    out = [f"Tempo de '{task}': {minutos(total)} no total"]
    for a in sorted(sums, key=lambda k: -sums[k]):
        out.append(f"- {a}: {minutos(sums[a])} ({counts[a]}x)")
    out.append(f"- o resto (ler codigo, escrever, pensar, git): {minutos(max(0, total - measured))}")
    return "\n".join(out)


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == "inicio":
        anotar("#inicio", 0, owner_message_time())
        with open(LOG, encoding="utf-8") as f:
            lines = f.read().splitlines()
        lines[-1] = lines[-1].rsplit("\t", 1)[0] + "\t" + " ".join(sys.argv[2:])
        with open(LOG, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines) + "\n")
        return 0
    if len(sys.argv) >= 2 and sys.argv[1] == "fim":
        sys.stdout.reconfigure(encoding="utf-8")
        print(fim())
        return 0
    if len(sys.argv) >= 5 and sys.argv[1] == "rodar" and sys.argv[3] == "--":
        with medir(sys.argv[2]):
            return subprocess.run(sys.argv[4:]).returncode
    sys.exit(__doc__)


if __name__ == "__main__":
    sys.exit(main())
