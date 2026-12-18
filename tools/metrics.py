"""Metricas automaticas da CLAIEngine.

Uso: python tools/metrics.py [--resumo arquivo.md]
Saida curta: so avisos e alertas, mais uma linha final. Alerta faz o programa sair com erro
(reprova o envio no GitHub); aviso so informa. Tempos medem a maquina, entao so geram aviso.
--resumo grava uma tabela em Markdown (no GitHub: a pagina do envio).
"""
import glob
import os
import re
import subprocess
import sys
import time

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Limites: (aviso, alerta). None = sem alerta.
LIMITES = {
    "documentos iniciais": (15, 25),        # KB: CLAUDE.md + DECISOES + COBERTURA (lidos em toda conversa)
    "CLAUDE.md": (3, 4),                     # KB
    "maior detalhe de decisao": (5, 10),     # KB, docs/decisoes/*.md (lidos sob demanda)
    "registros desde a ultima faxina": (60, None),  # many deliveries a day (17/12/2026): 20 was every two days  # ver docs/FAXINA.md
    "arquivos acima de 300 linhas": (0, None),
    "maior arquivo": (500, 500),             # linhas
    "modulos incluidos por arquivo": (6, 10),
    "regras de ligacao violadas": (0, 0),
    "tempo dos testes": (5, None),           # segundos, por prototipo
    "custo por passo": (4, None),            # ms com 500 objetos (Lua + fisica)
    "tamanho da foto": (1024, None),         # KB
}
DOCS_INICIAIS = ["CLAUDE.md", "docs/DECISOES.md", "docs/COBERTURA.md"]
# Quem pode incluir o que: (padrao do include, arquivos permitidos)
REGRAS = [
    (re.compile(r'#include\s*<Jolt/'), {"physics.cpp", "fisica.cpp"}, "so physics.cpp ve o Jolt"),
    (re.compile(r'#include\s*"(lua|lauxlib|lualib)\.h"'), {"script.cpp", "lua_math.cpp", "lua_objects.cpp", "lua_environment.cpp", "lua_navigation.cpp", "lua_values.cpp", "lua_sound.cpp", "lua_match.cpp", "lua_terrain.cpp", "lua_support.h", "lua_matematica.cpp", "lua_objetos.cpp", "lua_apoio.h"}, "so script.cpp e os arquivos lua_* veem o Lua"),
    (re.compile(r'#include\s*"(Recast|Detour)\w*\.h"'), {"navigation.cpp", "nav_piece.cpp", "nav_piece.h"}, "so navigation.cpp e nav_piece veem o Recast e o Detour"),
    (re.compile(r'#include\s*"nav_piece\.h"'), {"navigation.cpp", "nav_piece.cpp"}, "so navigation.cpp ve nav_piece.h (o Recast fica escondido)"),
    (re.compile(r'#include\s*"miniaudio\.h"'), {"audio.cpp"}, "so audio.cpp ve o miniaudio"),
    (re.compile(r'#include\s*"cgltf\.h"'), {"model.cpp", "modelo.cpp"}, "so model.cpp ve o cgltf"),
    (re.compile(r'#include\s*"ufbx\.h"'), {"fbx_import.h", "asset_info.cpp"}, "so fbx_import.h (character_asset, retarget) e a ferramenta asset_info veem o ufbx"),
    (re.compile(r'#include\s*"ozz/'), {"character_asset.cpp", "character_asset.h", "animator.cpp", "animator_ik.cpp", "animator_internal.h", "fbx_import.h", "retarget.h", "retarget.cpp"}, "so character_asset, retarget e animator veem o ozz"),
    (re.compile(r'#include\s*<SDL3/'), {"video.cpp", "input.cpp", "video_internal.h", "overlay_gpu.cpp", "skinned_gpu.cpp", "editor_panel.cpp"}, "so video.cpp, video_internal.h, overlay_gpu.cpp, skinned_gpu.cpp, input.cpp e editor_panel.cpp veem o SDL"),
    (re.compile(r'#include\s*"(imgui|backends/imgui)'), {"editor_panel.cpp", "editor_ui.cpp", "editor_ui_layout.cpp", "editor_ui_tools.cpp", "editor_ui_pieces.cpp", "editor_ui_objects.cpp", "editor_ui_tuning.cpp", "editor_ui_bar.cpp", "editor_ui_numbers.cpp", "editor_ui_groups.cpp", "editor_ui_maps.cpp", "editor_ui_notebook.cpp", "editor_ui_words.cpp", "test_notebook.cpp", "test_words.cpp"}, "so editor_panel.cpp e editor_ui*.cpp veem o Dear ImGui"),
]

medidas = []  # dicionarios: nome, valor, unidade, limite, estado, detalhe


def medir(nome, valor, unidade, chave=None, detalhe=""):
    aviso, alerta = LIMITES[chave or nome]
    estado = "ok"
    if alerta is not None and valor > alerta:
        estado = "ALERTA"
    elif valor > aviso:
        estado = "AVISO"
    limite = f"{aviso}" + (f" / {alerta}" if alerta is not None else "")
    medidas.append(dict(nome=nome, valor=valor, unidade=unidade, limite=limite, estado=estado, detalhe=detalhe))


def rel(caminho):
    return os.path.relpath(caminho, RAIZ).replace("\\", "/")


def arquivos_de_codigo():
    padroes = ["engine/src/*/*", "engine/tests/*", "engine/shaders/*", "prototipos/*/src/*", "prototipos/*/testes/*", "prototipos/*/jogo/*.lua",
               "prototipos/*/ferramentas/*.py", "tools/*.py"]
    for p in padroes:
        for c in sorted(glob.glob(os.path.join(RAIZ, p))):
            if os.path.isfile(c):
                yield c


def medir_documentos():
    total = sum(os.path.getsize(os.path.join(RAIZ, d)) for d in DOCS_INICIAIS) / 1024
    medir("documentos iniciais", round(total, 1), "KB", detalhe=" + ".join(DOCS_INICIAIS))
    medir("CLAUDE.md", round(os.path.getsize(os.path.join(RAIZ, "CLAUDE.md")) / 1024, 1), "KB")
    detalhes = sorted(glob.glob(os.path.join(RAIZ, "docs/decisoes/*.md")), key=os.path.getsize)
    if detalhes:
        medir("maior detalhe de decisao", round(os.path.getsize(detalhes[-1]) / 1024, 1), "KB", detalhe=rel(detalhes[-1]))


def medir_codigo():
    maior, maior_nome, maior_inc, maior_inc_nome, violacoes, grandes = 0, "", 0, "", [], []
    for c in arquivos_de_codigo():
        with open(c, encoding="utf-8", errors="replace") as f:
            texto = f.read()
        linhas = texto.count("\n")
        if linhas > 300:
            grandes.append(f"{rel(c)} ({linhas})")
        if linhas > maior:
            maior, maior_nome = linhas, rel(c)
        if c.endswith((".cpp", ".h")):
            pasta = os.path.dirname(c)
            locais = [i for i in re.findall(r'#include\s*"([^"]+)"', texto) if os.path.exists(os.path.join(pasta, i))]
            if len(locais) > maior_inc:
                maior_inc, maior_inc_nome = len(locais), rel(c)
            for padrao, permitidos, regra in REGRAS:
                if padrao.search(texto) and os.path.basename(c) not in permitidos:
                    violacoes.append(f"{rel(c)} ({regra})")
    medir("arquivos acima de 300 linhas", len(grandes), "", detalhe="; ".join(grandes))
    medir("maior arquivo", maior, "linhas", detalhe=maior_nome)
    medir("modulos incluidos por arquivo", maior_inc, "", detalhe=maior_inc_nome)
    medir("regras de ligacao violadas", len(violacoes), "", detalhe="; ".join(violacoes))


def achar_testes(nome):
    pasta = "engine" if nome == "engine" else f"prototipos/{nome}"
    exe = "testes" if nome[:3] in ("p1-", "p2-", "p3-", "p4-") else "tests"  # os prototipos 1 a 4 ficaram como eram
    for c in [f"{pasta}/build/Release/{exe}.exe", f"build/{nome}/Release/{exe}.exe",
              f"build/{nome}/{exe}", f"{pasta}/build/{exe}"]:
        if os.path.exists(os.path.join(RAIZ, c)):
            return os.path.join(RAIZ, c)
    return None


FERRAMENTAS = ["test_cache_dates.py", "test_game_test.py", "test_backup.py", "test_listen.py"]  # os mesmos do GitHub (testes.yml)


def medir_execucao():
    for t in FERRAMENTAS:  # ~2 s: falha aqui, antes do envio, e nao so no GitHub (17/12/2026)
        r = subprocess.run([sys.executable, os.path.join(RAIZ, "tools", t)], capture_output=True, text=True, errors="replace")
        if r.returncode != 0:
            medidas.append(dict(nome=f"testes: {t}", valor=r.returncode, unidade="", limite="0", estado="ALERTA",
                                detalhe=(r.stderr or r.stdout).strip()[-120:]))
    for p in ["engine"] + sorted(os.listdir(os.path.join(RAIZ, "prototipos"))):
        exe = achar_testes(p)
        if not exe:
            print(f"aviso: {p} nao compilado, tempo dos testes nao medido")
            continue
        t = time.perf_counter()
        r = subprocess.run([exe], capture_output=True, text=True)
        segundos = round(time.perf_counter() - t, 2)
        medir(f"tempo dos testes: {p}", segundos, "s", chave="tempo dos testes", detalhe=r.stdout.strip()[-40:])
        if r.returncode != 0:
            medidas.append(dict(nome=f"testes: {p}", valor=r.returncode, unidade="", limite="0", estado="ALERTA",
                                detalhe="testes falharam"))
        if p == "engine":
            saida = subprocess.run([exe, "--medir"], capture_output=True, text=True).stdout
            m = re.search(r"lua ([\d.]+) ms, fisica ([\d.]+) ms", saida)
            f = re.search(r"foto: (\d+) KB", saida)
            if m:
                medir("custo por passo", round(float(m[1]) + float(m[2]), 2), "ms", detalhe=f"lua {m[1]} + fisica {m[2]}")
            if f:
                medir("tamanho da foto", int(f[1]), "KB")


def medir_faxina():
    git = lambda *a: subprocess.run(["git", *a], cwd=RAIZ, capture_output=True, text=True).stdout.strip()
    marcas = git("tag", "--list", "faxina-*", "--sort=-creatordate").split()
    if not marcas:
        print("aviso: nenhuma marca faxina-N no git (no GitHub, o checkout precisa de fetch-depth: 0)")
        return
    n = int(git("rev-list", "--count", f"{marcas[0]}..HEAD") or 0)
    medir("registros desde a ultima faxina", n, "", detalhe=marcas[0])


def main():
    medir_faxina()
    medir_documentos()
    medir_codigo()
    medir_execucao()
    for m in medidas:
        if m["estado"] != "ok":
            extra = f" ({m['detalhe']})" if m["detalhe"] else ""
            print(f"{m['estado']} {m['nome']}: {m['valor']} {m['unidade']} (limite {m['limite']}){extra}")
    alertas = sum(m["estado"] == "ALERTA" for m in medidas)
    avisos = sum(m["estado"] == "AVISO" for m in medidas)
    print(f"metricas: {len(medidas) - alertas - avisos} ok, {avisos} avisos, {alertas} alertas")
    if "--resumo" in sys.argv:
        destino = sys.argv[sys.argv.index("--resumo") + 1]
        with open(destino, "a", encoding="utf-8") as f:
            f.write("### Metricas\n\n| medida | valor | limite (aviso / alerta) | estado | detalhe |\n|---|---|---|---|---|\n")
            for m in medidas:
                f.write(f"| {m['nome']} | {m['valor']} {m['unidade']} | {m['limite']} | {m['estado']} | {m['detalhe']} |\n")
    return 1 if alertas else 0


if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import tempo
    with tempo.medir("medir o codigo (metricas)"):
        code = main()
    sys.exit(code)
