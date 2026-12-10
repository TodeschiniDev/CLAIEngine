"""Baixa os materiais do ambientCG (licenca CC0) usados nas texturas do jogo, para inbox/<REQ>/fonte/ (fora do git),
onde o docs/pedidos/LEIAME.md manda guardar os originais.

Uso: python tools/textures/fetch_ambientcg.py      Saida curta: "ambientcg ok (N itens)" ou o erro.
Ja baixado e conferido = nao baixa de novo. Para trocar um material: id E sha256 aqui.
Separado de tools/download.py de proposito: so quem refaz texturas precisa (cerca de 160 MB); o CI nao.
"""
import hashlib
import os
import sys
import urllib.request
import zipfile

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# id do ambientCG (versao 2K-JPG), sha256 do zip, pedido que usa
ITENS = [
    ("Road013A", "8cf3bc394464c919b5b873424b16f6a3be92ca4a81bab83bb88f003320436cd9", "REQ-01"),
    ("Road013C", "90963f8b1813da0e9fd4145fbec55148fba0ef8d1fbbcac6437732b4c3d4b2c4", "REQ-01"),
    ("Ground103", "6557e7cd452a1dc0d402c69a13b32f9ae082e7ef3dfab4fb1b49a4ffc7b1afa5", "REQ-01"),
    ("Concrete032", "beec292ab3eecd7664ddd3c73ba16590ce0babe9dfbc5f8c0a7e23d3a17df8e4", "REQ-01"),
    ("PavingStones099", "39f216ecff226f225eaaf818fd75b71907d2f2c9b9c34a5abbb757eed59b6d4a", "REQ-01"),
    ("PaintedMetal004", "2ebc9feab92e00aa026d538b5ad068d573258eb4509245efb67eb29583d574fa", "REQ-02"),
    ("Metal016", "0fbb57ee6787731f538f711223109eb5539287f8c0eda7ccba690858c3ece213", "REQ-02"),
    ("Wood092", "4c392495ec8689024659de2099f538089556d77dd7c2f2c2d70a707fa7d29d54", "REQ-02"),
]


def sha256(caminho):
    h = hashlib.sha256()
    with open(caminho, "rb") as f:
        for bloco in iter(lambda: f.read(1 << 20), b""):
            h.update(bloco)
    return h.hexdigest()


def main():
    for asset, soma, pedido in ITENS:
        destino = os.path.join(RAIZ, "inbox", pedido, "fonte")
        os.makedirs(destino, exist_ok=True)
        zip_ = os.path.join(destino, asset + ".zip")
        if not (os.path.exists(zip_) and sha256(zip_) == soma):
            url = f"https://ambientcg.com/get?file={asset}_2K-JPG.zip"
            req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
            with urllib.request.urlopen(req, timeout=120) as r, open(zip_, "wb") as f:
                f.write(r.read())
            if sha256(zip_) != soma:
                sys.exit(f"ERRO: {asset}: assinatura diferente (o site trocou o arquivo?)")
        pasta = os.path.join(destino, asset)
        if not os.path.isdir(pasta):
            with zipfile.ZipFile(zip_) as z:
                z.extractall(pasta)
    print(f"ambientcg ok ({len(ITENS)} itens)")


if __name__ == "__main__":
    main()
