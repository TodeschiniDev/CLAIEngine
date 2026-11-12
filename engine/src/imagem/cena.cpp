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
    for (const Enfeite& e : m.enfeites) {  // pecas so de desenho, presas a um objeto (somem com ele)
        for (const Objeto& o : m.estado.objetos) {
            if (o.nome != e.objeto) continue;
            Desenho d;
            d.malha = e.forma == Forma::esfera ? malhas.esfera : malhas.cubo;
            Vetor p = m.fisica.posicao(o.corpo);
            float pos[3] = {float(p.x + e.desvio.x), float(p.y + e.desvio.y), float(p.z + e.desvio.z)};
            const float reto[4] = {0, 0, 0, 1};
            d.modelo = Mat4::objeto(pos, reto, float(e.tamanho));
            for (int i = 0; i < 3; i++) d.cor[i] = e.cor[i];
            d.brilho = float(e.brilho);
            cena.push_back(d);
        }
    }
    return cena;
}

namespace {
// Posicao de uma luz: a do objeto que ela segue ou a fixa. Devolve false se o objeto seguido sumiu.
bool posicao_da_luz(const Mundo& m, const std::string& objeto, const Vetor& fixa, float r[3]) {
    Vetor p = fixa;
    bool achou = objeto.empty();
    for (const Objeto& o : m.estado.objetos)
        if (!objeto.empty() && o.nome == objeto) p = m.fisica.posicao(o.corpo), achou = true;
    r[0] = float(p.x), r[1] = float(p.y), r[2] = float(p.z);
    return achou;
}
// Forca da luz pelo combustivel do objeto: 1 com folga, cai abaixo da reserva, 0 sem combustivel.
float forca(const Mundo& m, const std::string& objeto, const std::string& combustivel, double reserva) {
    if (combustivel.empty()) return 1;
    for (const Objeto& o : m.estado.objetos) {
        if (o.nome != objeto) continue;
        auto it = o.valores.find(combustivel);
        if (it == o.valores.end() || it->second.texto) return 1;
        double f = reserva > 0 ? it->second.numero / reserva : (it->second.numero > 0 ? 1 : 0);
        return float(std::fmax(0.0, std::fmin(1.0, f)));
    }
    return 1;
}
}  // namespace

Iluminacao montar_luz(const Mundo& m) {
    Iluminacao l;
    const Ambiente& a = m.ambiente;
    for (int i = 0; i < 3; i++) l.ceu[i] = a.ceu[i], l.nevoa[i] = a.nevoa[i];
    l.luz_geral = float(a.luz_geral), l.sol = float(a.sol);
    l.nevoa_inicio = float(a.nevoa_inicio), l.nevoa_fim = float(a.nevoa_fim);
    if (a.mudanca.existe) {  // ceu que muda com o tempo (ex.: amanhecer)
        const MudancaAmbiente& x = a.mudanca;
        float t = float((double(m.estado.passo) * PASSO_SEGUNDOS - x.de) / (x.ate - x.de));
        t = t < 0 ? 0 : (t > 1 ? 1 : t);
        for (int i = 0; i < 3; i++) l.ceu[i] += (x.ceu[i] - l.ceu[i]) * t, l.nevoa[i] += (x.nevoa[i] - l.nevoa[i]) * t;
        l.luz_geral += (float(x.luz_geral) - l.luz_geral) * t, l.sol += (float(x.sol) - l.sol) * t;
    }
    for (const Luz& z : m.luzes) {
        if (l.n_pontos >= 8) break;
        Iluminacao::Ponto& p = l.pontos[l.n_pontos];
        if (!posicao_da_luz(m, z.objeto, z.pos, p.pos)) continue;  // objeto sumiu: a luz vai junto
        l.n_pontos++;
        for (int i = 0; i < 3; i++) p.cor[i] = z.cor[i];
        p.alcance = float(z.alcance), p.intensidade = float(z.intensidade) * forca(m, z.objeto, z.combustivel, z.reserva);
        p.borda = float(z.borda);
    }
    if (m.farol.existe) {
        const Farol& f = m.farol;
        l.tem_farol = true;
        posicao_da_luz(m, f.objeto, f.pos, l.farol_pos);
        float ang = float(double(m.estado.passo) * PASSO_SEGUNDOS * f.giro);
        float ci = std::cos(float(f.inclinacao));
        l.farol_dir[0] = std::cos(ang) * ci, l.farol_dir[1] = std::sin(float(f.inclinacao)), l.farol_dir[2] = std::sin(ang) * ci;
        l.farol_cos = std::cos(float(f.abertura)), l.farol_alcance = float(f.alcance);
        for (int i = 0; i < 3; i++) l.farol_cor[i] = f.cor[i];
        l.farol_intensidade = float(f.intensidade) * forca(m, f.objeto, f.combustivel, f.reserva);
    }
    return l;
}

Tela montar_tela(const Mundo& m, int largura, int altura) {
    Tela t;
    const float L = float(largura), A = float(altura), letra = A * 0.035f;
    for (const Painel& p : m.paineis) {
        double v = 0;
        for (const Objeto& o : m.estado.objetos) {
            auto it = o.valores.find(p.valor);
            if (o.nome == p.objeto && it != o.valores.end() && !it->second.texto) v = it->second.numero;
        }
        const float x = float(p.x) * L, y = float(p.y) * A, w = float(p.largura) * L, h = letra * 0.45f;
        const float frac = float(std::fmax(0.0, std::fmin(1.0, v / p.maximo)));
        Tela::Texto tx;
        tx.x = x, tx.y = y, tx.tamanho = letra, tx.texto = m.textos(p.rotulo);
        for (int i = 0; i < 3; i++) tx.cor[i] = p.cor[i];
        tx.cor[3] = 0.9f;
        t.textos.push_back(tx);
        Tela::Retangulo fundo{x, y + letra * 1.25f, w, h, {0, 0, 0, 0.55f}};
        Tela::Retangulo cheio{x, y + letra * 1.25f, w * frac, h, {p.cor[0], p.cor[1], p.cor[2], 0.85f}};
        t.retangulos.push_back(fundo);
        t.retangulos.push_back(cheio);
    }
    return t;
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

std::string comando_do_jogador(const ControleJogador& c, const Vista& v, bool& andando) {
    if (c.pular) return "pular";
    if (c.acao) return "acao";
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
