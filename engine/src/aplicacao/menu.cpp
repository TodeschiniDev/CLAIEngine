#include "menu.h"

void Menus::abrir(Modo m, std::string t, std::vector<std::pair<std::string, std::string>> o) {
    estado = m, titulo = std::move(t), opcoes = std::move(o), escolhida = 0;
}

void Menus::abrir_inicio(const MenuInicial& m) {
    if (!m.existe) return fechar();
    std::vector<std::pair<std::string, std::string>> o;
    for (const auto& [texto, comando] : m.opcoes) o.push_back({texto, "jogar " + comando});
    o.push_back({"sair", "sair"});
    abrir(Modo::inicio, m.titulo, o);
}

void Menus::abrir_pausa() { abrir(Modo::pausa, "pausado", {{"continuar", "continuar"}, {"recomecar", "recomecar"}, {"sair", "sair"}}); }

void Menus::abrir_fim(const std::string& chave) {
    abrir(Modo::fim, chave, {{"jogar_de_novo", "inicio"}, {"sair", "sair"}});
}

std::string Menus::tratar(const Controles& c) {
    if (!aberto() || opcoes.empty()) return "";
    if (c.pausar && estado == Modo::pausa) return fechar(), "continuar";
    if (c.menu_cima) escolhida = (escolhida + opcoes.size() - 1) % opcoes.size();
    if (c.menu_baixo) escolhida = (escolhida + 1) % opcoes.size();
    if (!c.confirmar) return "";
    std::string acao = opcoes[escolhida].second;
    if (acao != "sair") fechar();
    return acao;
}

Tela Menus::desenhar(const Textos& t, const Fonte& f, int largura, int altura) const {
    Tela tela;
    if (!aberto()) return tela;
    const float L = float(largura), A = float(altura), grande = A * 0.08f, letra = A * 0.045f;
    tela.retangulos.push_back({0, 0, L, A, {0.01f, 0.015f, 0.03f, estado == Modo::inicio ? 0.75f : 0.6f}});
    auto centralizado = [&](const std::string& s, float y, float tam, const float cor[4]) {
        Tela::Texto x;
        x.texto = s, x.tamanho = tam, x.x = (L - f.largura(s, tam)) / 2, x.y = y;
        for (int i = 0; i < 4; i++) x.cor[i] = cor[i];
        tela.textos.push_back(x);
    };
    const float claro[4] = {0.95f, 0.88f, 0.7f, 1}, apagado[4] = {0.6f, 0.62f, 0.7f, 0.9f}, aceso[4] = {1, 0.8f, 0.4f, 1};
    if (!titulo.empty()) centralizado(t(titulo), A * 0.3f, grande, claro);
    for (size_t i = 0; i < opcoes.size(); i++) {
        std::string s = t(opcoes[i].first);
        centralizado(i == escolhida ? "> " + s + " <" : s, A * 0.5f + float(i) * letra * 1.6f, letra,
                     i == escolhida ? aceso : apagado);
    }
    return tela;
}

std::string Menus::descrever(const Textos& t) const {
    if (!aberto()) return "jogando (sem menu)";
    std::string r = t(titulo) + ":";
    for (size_t i = 0; i < opcoes.size(); i++) r += i == escolhida ? " [" + t(opcoes[i].first) + "]" : " " + t(opcoes[i].first);
    return r;
}

std::string Menus::escolher(size_t n) {
    if (!aberto() || n < 1 || n > opcoes.size()) return "";
    escolhida = n - 1;
    Controles c;
    c.confirmar = true;
    return tratar(c);
}
