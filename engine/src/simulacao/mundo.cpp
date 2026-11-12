#include "mundo.h"
#include <stdexcept>

Foto fotografar(const Mundo& m) { return {m.estado, m.fisica.salvar()}; }

// Recria a fisica exatamente com os corpos da foto (objetos criados depois somem, destruidos voltam),
// sempre do mesmo jeito: quem restaurar a mesma foto fica com a mesma fisica.
void restaurar(Mundo& m, const Foto& f) {
    m.estado = f.estado;
    m.a_criar.clear();
    m.a_destruir.clear();
    m.fisica.reiniciar();
    for (const Objeto& o : m.estado.objetos)
        m.fisica.criar(o.forma, o.meia_altura, o.origem, o.movel, o.corpo);
    if (!m.fisica.restaurar(f.fisica)) throw std::runtime_error("fisica nao aceitou a foto");
}

void adicionar(Mundo& m, Objeto o) {
    Estado& e = m.estado;
    if (achar(m, o.nome)) throw std::runtime_error("ja existe um objeto chamado '" + o.nome + "'");
    uint32_t indice;
    if (!e.corpos_livres.empty()) indice = e.corpos_livres.back(), e.corpos_livres.pop_back();
    else if (e.proximo_corpo < Fisica::MAX_CORPOS) indice = e.proximo_corpo++;
    else throw std::runtime_error("limite de " + std::to_string(Fisica::MAX_CORPOS) + " objetos");
    o.corpo = m.fisica.criar(o.forma, o.meia_altura, o.origem, o.movel, indice);
    e.objetos.push_back(o);
}

void aplicar_pedidos(Mundo& m) {
    for (const std::string& nome : m.a_destruir) {
        auto& lista = m.estado.objetos;
        for (size_t i = 0; i < lista.size(); i++)
            if (lista[i].nome == nome) {
                m.fisica.remover(lista[i].corpo);
                m.estado.corpos_livres.push_back(lista[i].corpo & 0x7FFFFF);  // indice sem o numero de sequencia
                lista.erase(lista.begin() + long(i));
                break;
            }
    }
    m.a_destruir.clear();
    std::vector<Objeto> pedidos;
    pedidos.swap(m.a_criar);
    for (Objeto& o : pedidos) adicionar(m, o);
}

uint64_t impressao(const Mundo& m) {
    uint64_t h = 1469598103934665603ull;
    auto bytes = [&h](const void* p, size_t n) {
        auto* b = static_cast<const unsigned char*>(p);
        for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 1099511628211ull;
    };
    bytes(&m.estado.passo, sizeof m.estado.passo);
    bytes(&m.estado.sorteio.s, sizeof m.estado.sorteio.s);
    bytes(m.estado.fim.data(), m.estado.fim.size());
    for (const Objeto& o : m.estado.objetos) {
        bytes(o.nome.data(), o.nome.size());
        for (const auto& [chave, v] : o.valores) {
            bytes(chave.data(), chave.size());
            if (v.texto) bytes(v.str.data(), v.str.size());
            else bytes(&v.numero, sizeof v.numero);
        }
    }
    std::string f = m.fisica.salvar();
    bytes(f.data(), f.size());
    return h;
}

Objeto* achar(Mundo& m, const std::string& nome) {
    for (Objeto& o : m.estado.objetos)
        if (o.nome == nome) return &o;
    return nullptr;
}

void construir_navegacao(Mundo& m) {
    if (!m.config_navegacao.ligada) return;
    std::vector<CaixaFixa> caixas;
    for (const Objeto& o : m.estado.objetos)
        if (!o.movel) caixas.push_back({o.origem, o.meia_altura});
    std::string erro = m.navegacao.construir(caixas, m.config_navegacao);
    if (!erro.empty()) throw std::runtime_error("navegacao{}: " + erro);
    m.registro.anotar(0, "mapa de caminhos: " + std::to_string(m.navegacao.poligonos()) + " poligonos");
}

std::string Textos::operator()(const std::string& chave) const {
    for (const std::string& i : {idioma, std::string("pt")}) {
        auto t = por_idioma.find(i);
        if (t == por_idioma.end()) continue;
        auto x = t->second.find(chave);
        if (x != t->second.end()) return x->second;
    }
    return chave;
}

bool Textos::tem(const std::string& chave) const {
    auto t = por_idioma.find("pt");
    return t != por_idioma.end() && t->second.count(chave) > 0;
}

Textos::Textos() {
    por_idioma["pt"] = {{"pausado", "Pausado"}, {"continuar", "Continuar"}, {"recomecar", "Recomeçar"},
                        {"sair", "Sair"}, {"jogar_de_novo", "Jogar de novo"}};
    por_idioma["en"] = {{"pausado", "Paused"}, {"continuar", "Continue"}, {"recomecar", "Restart"},
                        {"sair", "Quit"}, {"jogar_de_novo", "Play again"}};
}
