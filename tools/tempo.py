"""How long each activity of a task took (owner, 18/12/2026: to see what costs the most time). The tools note their own time
(game_test.py, metrics.py; a build through 'rodar'); the rest of the task = reading, writing, thinking. Log: tempos/registro.txt
(outside git), one line each: date, activity, seconds.

python tools/tempo.py inicio "<tarefa>"        a task starts
python tools/tempo.py rodar "<atividade>" -- <command ...>   runs it, notes its time, returns its exit code
python tools/tempo.py fim                      the task's summary (Portuguese, for the report), since the last inicio
"""
import contextlib
import datetime
import os
import subprocess
import sys
import time

LOG = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "tempos", "registro.txt")


def anotar(atividade, segundos):
    try:
        os.makedirs(os.path.dirname(LOG), exist_ok=True)
        with open(LOG, "a", encoding="utf-8", newline="\n") as f:
            f.write(f"{datetime.datetime.now():%Y-%m-%d %H:%M:%S}\t{atividade}\t{segundos:.0f}\n")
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
        anotar("#inicio", 0)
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
