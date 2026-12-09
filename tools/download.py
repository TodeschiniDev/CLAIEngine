"""Baixa as dependencias grandes (fora do git) para .downloads/, conferindo a assinatura (sha256).

Uso: python tools/download.py      Saida curta: "baixados ok (N itens)" ou o erro.
Ja baixado e conferido = nao baixa de novo. Para mudar versao: trocar url E sha256 aqui
(e registrar em docs/LICENCAS.md).
"""
import hashlib
import os
import platform
import shutil
import subprocess
import sys
import urllib.request
import zipfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DESTINO = os.path.join(RAIZ, ".downloads")
GH = "https://github.com"

# nome, sistema (None = todos), url, sha256
ITENS = [
    ("SDL3-3.4.18", None, f"{GH}/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-3.4.18.zip",
     "9cd42377704398796071b8597cd7e21da254a43bad98c4199739647adc13fa6f"),
    ("glslang", "Windows", f"{GH}/KhronosGroup/glslang/releases/download/16.6.0/glslang-16.6.0-windows-x86_64-release.zip",
     "82bf434e69b9bb4829de7e2b4bc2c5e7a7861e53d66cf75e5cc70f5f694a8d9b"),
    ("glslang", "Linux", f"{GH}/KhronosGroup/glslang/releases/download/16.6.0/glslang-16.6.0-linux-x86_64-release.zip",
     "a3fc4f083b1793eb53e55fa3577ac9649ffbe0340715e30d116290fb5382393f"),
    # Dear ImGui (MIT), versao docking: paineis do editor que se prendem e saem da janela (so no PC de desenvolvimento).
    ("imgui-1.93.0-docking", None, f"{GH}/ocornut/imgui/archive/refs/tags/v1.93.0-docking.zip",
     "302ccb19cf6ff803ebc970b4f96d59c95dd3a32169453ad5c503cab67c057992"),
    # Lucide (ISC): icones dos paineis do editor, como fonte (so no PC de desenvolvimento).
    ("lucide-font-1.89.0", None, f"{GH}/lucide-icons/lucide/releases/download/1.89.0/lucide-font-1.89.0.zip",
     "3fdec16592a90b7475e0be544ae525c13c717af0d6b56d49fc2d11ec6eb2617b"),
    # Lavapipe (placa de video simulada) para Windows; no Linux vem do pacote mesa-vulkan-drivers.
    ("mesa", "Windows", f"{GH}/pal1000/mesa-dist-win/releases/download/26.2.5/mesa3d-26.2.5-release-msvc.7z",
     "997123ef4ce8896204ab912d5b54f19372c487ff9835bcefafa2fca23b8953c2"),
]


def sha256(caminho):
    h = hashlib.sha256()
    with open(caminho, "rb") as f:
        for bloco in iter(lambda: f.read(1 << 20), b""):
            h.update(bloco)
    return h.hexdigest()


def extrair(arquivo, pasta):
    os.makedirs(pasta, exist_ok=True)
    if arquivo.endswith(".zip"):
        with zipfile.ZipFile(arquivo) as z:
            z.extractall(pasta)
            for info in z.infolist():  # zipfile perde a marca de executavel (Linux)
                modo = info.external_attr >> 16
                if modo & 0o111:
                    os.chmod(os.path.join(pasta, info.filename), modo & 0o777)
    else:  # .7z: o tar do proprio Windows (libarchive) abre
        tar = os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), "System32", "tar.exe")
        subprocess.run([tar, "-xf", arquivo, "-C", pasta], check=True)


# Instrucoes para IAs que vem dentro de projetos de third_party (ex.: o SDL traz CLAUDE.md e AGENTS.md).
# Sao regras para trabalhar NAQUELE projeto; aqui so gastariam tokens e misturariam instrucoes.
INSTRUCOES_DE_IA = {"CLAUDE.md", "AGENTS.md", "GEMINI.md", ".cursorrules", "copilot-instructions.md"}


def apagar_instrucoes_de_ia():
    apagados = 0
    for pasta, _, arquivos in os.walk(DESTINO):
        for a in arquivos:
            if a in INSTRUCOES_DE_IA:
                os.remove(os.path.join(pasta, a))
                apagados += 1
    return apagados


def main():
    sistema = platform.system()
    os.makedirs(DESTINO, exist_ok=True)
    n = 0
    for nome, so, url, esperado in ITENS:
        if so and so != sistema:
            continue
        pasta = os.path.join(DESTINO, nome)
        marca = os.path.join(pasta, ".conferido")
        if os.path.exists(marca) and open(marca).read() == esperado:
            n += 1
            continue
        arquivo = os.path.join(DESTINO, url.rsplit("/", 1)[1])
        if not os.path.exists(arquivo) or sha256(arquivo) != esperado:
            urllib.request.urlretrieve(url, arquivo)
        obtido = sha256(arquivo)
        if obtido != esperado:
            os.remove(arquivo)
            sys.exit(f"ERRO {nome}: assinatura nao confere (esperado {esperado[:12]}..., veio {obtido[:12]}...)")
        shutil.rmtree(pasta, ignore_errors=True)
        extrair(arquivo, pasta)
        os.remove(arquivo)
        with open(marca, "w") as f:
            f.write(esperado)
        n += 1
    apagados = apagar_instrucoes_de_ia()
    print(f"baixados ok ({n} itens)" + (f"; {apagados} arquivos de instrucoes de IA apagados" if apagados else ""))


if __name__ == "__main__":
    main()
