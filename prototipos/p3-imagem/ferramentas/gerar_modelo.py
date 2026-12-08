"""Gera jogo/robo.gltf: um robo de caixas coloridas (arte propria, sem licenca de third_party).

Uso: python ferramentas/gerar_modelo.py   (edite PECAS para mudar o robo)
glTF 2.0 com dados embutidos: POSITION, NORMAL, COLOR_0 e indices.
"""
import base64
import json
import os
import struct

# nome: (centro x, y, z), (meia largura, meia altura, meia profundidade), cor rgb
PECAS = {
    "corpo": ((0, 1.2, 0), (0.45, 0.5, 0.3), (0.85, 0.35, 0.15)),
    "cabeca": ((0, 2.0, 0), (0.3, 0.25, 0.28), (0.9, 0.9, 0.85)),
    "olho_e": ((-0.12, 2.05, 0.29), (0.06, 0.06, 0.02), (0.1, 0.6, 0.95)),
    "olho_d": ((0.12, 2.05, 0.29), (0.06, 0.06, 0.02), (0.1, 0.6, 0.95)),
    "braco_e": ((-0.6, 1.25, 0), (0.12, 0.45, 0.12), (0.3, 0.3, 0.35)),
    "braco_d": ((0.6, 1.25, 0), (0.12, 0.45, 0.12), (0.3, 0.3, 0.35)),
    "perna_e": ((-0.2, 0.35, 0), (0.14, 0.35, 0.14), (0.25, 0.25, 0.3)),
    "perna_d": ((0.2, 0.35, 0), (0.14, 0.35, 0.14), (0.25, 0.25, 0.3)),
}

# Faces da caixa: normal e os dois eixos que percorrem a face
FACES = [((1, 0, 0), 1, 2), ((-1, 0, 0), 2, 1), ((0, 1, 0), 2, 0), ((0, -1, 0), 0, 2), ((0, 0, 1), 0, 1), ((0, 0, -1), 1, 0)]


def caixa(centro, meio, cor, pos, nor, cores, idx):
    for normal, a, b in FACES:
        base = len(pos)
        eixo = [i for i in range(3) if normal[i] != 0][0]
        for sa, sb in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            p = [0.0, 0.0, 0.0]
            p[eixo] = normal[eixo] * meio[eixo]
            p[a], p[b] = sa * meio[a], sb * meio[b]
            pos.append(tuple(centro[i] + p[i] for i in range(3)))
            nor.append(normal)
            cores.append(cor)
        idx += [base, base + 1, base + 2, base, base + 2, base + 3]


def main():
    pos, nor, cores, idx = [], [], [], []
    for centro, meio, cor in PECAS.values():
        caixa(centro, meio, cor, pos, nor, cores, idx)
    # Garante a ordem anti-horaria vista de fora (frente = normal)
    for t in range(0, len(idx), 3):
        a, b, c = (pos[i] for i in idx[t:t + 3])
        u = [b[i] - a[i] for i in range(3)]
        v = [c[i] - a[i] for i in range(3)]
        cruz = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        if sum(cruz[i] * nor[idx[t]][i] for i in range(3)) < 0:
            idx[t + 1], idx[t + 2] = idx[t + 2], idx[t + 1]
    blocos = [b"".join(struct.pack("<3f", *x) for x in lista) for lista in (pos, nor, cores)]
    blocos.append(struct.pack(f"<{len(idx)}I", *idx))
    dados, vistas, inicio = b"", [], 0
    for i, b in enumerate(blocos):
        vistas.append({"buffer": 0, "byteOffset": inicio, "byteLength": len(b), "target": 34963 if i == 3 else 34962})
        dados += b
        inicio += len(b)
    n = len(pos)
    acessores = [
        {"bufferView": 0, "componentType": 5126, "count": n, "type": "VEC3",
         "min": [min(p[i] for p in pos) for i in range(3)], "max": [max(p[i] for p in pos) for i in range(3)]},
        {"bufferView": 1, "componentType": 5126, "count": n, "type": "VEC3"},
        {"bufferView": 2, "componentType": 5126, "count": n, "type": "VEC3"},
        {"bufferView": 3, "componentType": 5125, "count": len(idx), "type": "SCALAR"},
    ]
    gltf = {
        "asset": {"version": "2.0", "generator": "CLAIEngine gerar_modelo.py"},
        "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": "robo"}],
        "meshes": [{"primitives": [{"attributes": {"POSITION": 0, "NORMAL": 1, "COLOR_0": 2}, "indices": 3}]}],
        "buffers": [{"byteLength": len(dados), "uri": "data:application/octet-stream;base64," + base64.b64encode(dados).decode()}],
        "bufferViews": vistas, "accessors": acessores,
    }
    destino = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "jogo", "robo.gltf")
    os.makedirs(os.path.dirname(destino), exist_ok=True)
    with open(destino, "w") as f:
        json.dump(gltf, f, indent=1)
    print(f"robo.gltf: {len(PECAS)} pecas, {n} vertices, {len(idx) // 3} triangulos")


if __name__ == "__main__":
    main()
