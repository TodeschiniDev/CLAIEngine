"""Prepara a conferencia do GitHub para reaproveitar a compilacao guardada (cache).

Problema: o compilador so recompila o arquivo cuja data e mais nova que o resultado dele, mas o GitHub
baixa o codigo com a data de "agora" em tudo, e ai tudo seria recompilado.
Solucao: todo arquivo ganha uma data antiga e fixa; so os que mudaram desde a compilacao guardada
ganham a data de agora. Na duvida (sem compilacao guardada, commit desconhecido, engine do jogo
trocada), apaga a pasta e compila do zero: nunca reaproveita o que nao sabe de onde veio.

Uso (na raiz do repositorio):
  python ferramentas/datas_para_cache.py build            antes de compilar
  python ferramentas/datas_para_cache.py build --gravar   depois dos testes passarem
Saida curta: uma linha.
"""
import os
import shutil
import subprocess
import sys
import time

ANTIGA = 946684800  # 01/01/2000
MARCA = ".commit_do_cache"


def git(*args):
    r = subprocess.run(["git", *args], capture_output=True, text=True, encoding="utf-8")
    return r.stdout.splitlines() if r.returncode == 0 else None


def main():
    pasta = sys.argv[1]
    marca = os.path.join(pasta, MARCA)
    atual = git("rev-parse", "HEAD")[0]
    if "--gravar" in sys.argv:
        os.makedirs(pasta, exist_ok=True)
        with open(marca, "w") as f:
            f.write(atual)
        print(f"cache: compilacao marcada com {atual[:7]}")
        return

    # Data antiga em tudo que e codigo: arquivos do git (com os da engine, se for um jogo) e downloads.
    arquivos = git("ls-files", "--recurse-submodules") or []
    for raiz in (".baixados", "motor/.baixados"):
        for d, _, nomes in os.walk(raiz):
            arquivos += [os.path.join(d, n) for n in nomes]
    for a in arquivos:
        if os.path.isfile(a):
            os.utime(a, (ANTIGA, ANTIGA))

    guardado = open(marca).read().strip() if os.path.isfile(marca) else ""
    mudados = git("diff", "--name-only", guardado, atual) if guardado else None
    submodulos = [l.split()[-1] for l in (git("config", "--file", ".gitmodules", "--get-regexp", "path") or [])]
    if mudados is None or any(m in submodulos for m in mudados):
        motivo = "sem compilacao guardada" if not guardado else "commit guardado desconhecido ou engine trocada"
        shutil.rmtree(pasta, ignore_errors=True)
        print(f"cache: {motivo}; compilando do zero")
        return
    agora = time.time()
    for m in mudados:
        if os.path.isfile(m):
            os.utime(m, (agora, agora))
    print(f"cache: reaproveitando {guardado[:7]}; {len(mudados)} arquivos mudaram")


if __name__ == "__main__":
    main()
