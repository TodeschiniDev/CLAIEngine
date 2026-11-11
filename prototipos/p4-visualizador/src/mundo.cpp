#include "mundo.h"
#include <stdexcept>

Foto fotografar(const Mundo& m) { return {m.estado, m.fisica.salvar()}; }

void restaurar(Mundo& m, const Foto& f) {
    if (!m.fisica.restaurar(f.fisica)) throw std::runtime_error("fisica nao aceitou a foto");
    m.estado = f.estado;
}

uint64_t impressao(const Mundo& m) {
    uint64_t h = 1469598103934665603ull;
    auto bytes = [&h](const void* p, size_t n) {
        auto* b = static_cast<const unsigned char*>(p);
        for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 1099511628211ull;
    };
    bytes(&m.estado.passo, sizeof m.estado.passo);
    bytes(&m.estado.sorteio.s, sizeof m.estado.sorteio.s);
    for (const Objeto& o : m.estado.objetos) bytes(o.nome.data(), o.nome.size());
    std::string f = m.fisica.salvar();
    bytes(f.data(), f.size());
    return h;
}

Objeto* achar(Mundo& m, const std::string& nome) {
    for (Objeto& o : m.estado.objetos)
        if (o.nome == nome) return &o;
    return nullptr;
}
