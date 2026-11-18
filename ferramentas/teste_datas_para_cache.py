"""Teste de datas_para_cache.py com repositorios de mentira (um "jogo" com uma "engine" como submodulo).

Uso: python ferramentas/teste_datas_para_cache.py      Saida curta: "datas_para_cache: N ok" ou a falha.
"""
import os
import subprocess
import sys
import tempfile
import time

FERRAMENTA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "datas_para_cache.py")
ANTIGA = 946684800


def git(pasta, *args):
    base = ["git", "-C", pasta, "-c", "user.name=teste", "-c", "user.email=teste@exemplo", "-c",
            "protocol.file.allow=always", "-c", "init.defaultBranch=main", "-c", "core.autocrlf=false"]
    subprocess.run(base + list(args), check=True, capture_output=True)


def escrever(caminho, texto):
    os.makedirs(os.path.dirname(caminho), exist_ok=True)
    with open(caminho, "w") as f:
        f.write(texto)


def ferramenta(jogo, *args, zero=False):
    env = dict(os.environ, COMPILAR_DO_ZERO="true" if zero else "")
    r = subprocess.run([sys.executable, FERRAMENTA, "build", *args], cwd=jogo, capture_output=True, text=True, env=env)
    if r.returncode != 0:
        raise SystemExit("datas_para_cache falhou:\n" + r.stderr)
    return r.stdout.strip()


def recente(caminho):
    return os.path.getmtime(caminho) > time.time() - 3600


def main():
    ok = 0

    def checar(cond, o_que):
        nonlocal ok
        if not cond:
            raise SystemExit("FALHOU datas_para_cache: " + o_que)
        ok += 1

    with tempfile.TemporaryDirectory() as t:
        motor, jogo = os.path.join(t, "motor_origem"), os.path.join(t, "jogo")
        for p in (motor, jogo):
            os.makedirs(p)
            git(p, "init", "-q")
        escrever(os.path.join(motor, "a.cpp"), "a1")
        escrever(os.path.join(motor, "b.cpp"), "b1")
        git(motor, "add", "-A")
        git(motor, "commit", "-qm", "c1")
        escrever(os.path.join(jogo, "jogo.lua"), "j1")
        git(jogo, "submodule", "add", "-q", motor, "motor")
        git(jogo, "add", "-A")
        git(jogo, "commit", "-qm", "j1")

        r = ferramenta(jogo)
        checar("sem compilacao guardada" in r, "primeira vez: " + r)
        escrever(os.path.join(jogo, "build", "x.obj"), "compilado")
        ferramenta(jogo, "--gravar")
        r = ferramenta(jogo)
        checar("0 arquivos mudaram" in r, "nada mudou: " + r)
        checar(os.path.getmtime(os.path.join(jogo, "motor", "a.cpp")) == ANTIGA, "data antiga no submodulo")

        # Engine nova: so o arquivo dela que mudou ganha data de agora; a compilacao guardada fica.
        escrever(os.path.join(motor, "b.cpp"), "b2")
        git(motor, "commit", "-qam", "c2")
        git(os.path.join(jogo, "motor"), "pull", "-q", "origin", "main")
        git(jogo, "commit", "-qam", "j2: engine nova")
        r = ferramenta(jogo)
        checar("1 arquivos mudaram" in r, "engine trocada: " + r)
        checar(recente(os.path.join(jogo, "motor", "b.cpp")), "b.cpp devia ter data de agora")
        checar(not recente(os.path.join(jogo, "motor", "a.cpp")), "a.cpp devia continuar antigo")
        checar(os.path.isfile(os.path.join(jogo, "build", "x.obj")), "compilacao guardada sumiu")

        # Pedido de compilar do zero (conferencia semanal) e commit guardado desconhecido: apaga tudo.
        r = ferramenta(jogo, zero=True)
        checar("compilando do zero" in r and not os.path.exists(os.path.join(jogo, "build")), "do zero: " + r)
        escrever(os.path.join(jogo, "build", ".commit_do_cache"), "0" * 40)
        r = ferramenta(jogo)
        checar("desconhecido" in r and not os.path.exists(os.path.join(jogo, "build")), "commit desconhecido: " + r)
    print(f"datas_para_cache: {ok} ok")


if __name__ == "__main__":
    main()
