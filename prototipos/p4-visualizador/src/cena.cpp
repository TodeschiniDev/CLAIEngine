#include "cena.h"
#include <cmath>
#include <cstdio>
#include <stdexcept>

std::vector<Desenho> montar_cena(const Mundo& m, const MalhasDaCena& malhas) {
    std::vector<Desenho> cena;
    cena.reserve(m.estado.objetos.size());
    for (const Objeto& o : m.estado.objetos) {
        Desenho d;
        d.malha = o.forma == Forma::esfera ? malhas.esfera : malhas.cubo;
        Vetor p = m.fisica.posicao(o.corpo);
        float pos[3] = {float(p.x), float(p.y), float(p.z)}, q[4];
        m.fisica.rotacao(o.corpo, q);
        d.modelo = Mat4::objeto(pos, q, float(o.meia_altura));
        for (int i = 0; i < 3; i++) d.cor[i] = o.cor[i];
        cena.push_back(d);
    }
    return cena;
}

std::unique_ptr<Jogo> nova_partida(const std::string& pasta, std::string& erro) {
    auto j = std::make_unique<Jogo>();
    try {
        carregar(*j, pasta);
    } catch (const std::exception& e) {
        erro = e.what();
        return nullptr;
    }
    return j;
}

std::string comando_do_jogador(const Controles& c, const Vista& v, bool& andando) {
    if (c.pular) return "pular";
    float frente = float(c.frente) - float(c.tras), lado = float(c.direita) - float(c.esquerda);
    if (frente == 0 && lado == 0) {
        if (!andando) return "";
        andando = false;
        return "mover 0 0";
    }
    andando = true;
    // Camera em (sin giro, cos giro) a partir do alvo: "frente" e o sentido oposto.
    float fx = -std::sin(v.giro), fz = -std::cos(v.giro), dx = std::cos(v.giro), dz = -std::sin(v.giro);
    float x = fx * frente + dx * lado, z = fz * frente + dz * lado;
    float n = std::sqrt(x * x + z * z);
    char buf[64];
    std::snprintf(buf, sizeof buf, "mover %.3f %.3f", x / n + 0.0f, z / n + 0.0f);  // + 0 tira o "-0"
    return buf;
}
