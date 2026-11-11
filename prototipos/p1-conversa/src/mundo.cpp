#include "mundo.h"
#include <cstring>

void fisica(Estado& e) {
    const double gravidade = -9.8, quique = 0.8;
    for (Objeto& o : e.objetos) {
        Corpo& c = o.corpo;
        c.vy += gravidade * PASSO_SEGUNDOS;
        c.x += c.vx * PASSO_SEGUNDOS;
        c.y += c.vy * PASSO_SEGUNDOS;
        if (c.y < 0) {
            c.y = 0;
            c.vy = -c.vy * quique;
            if (c.vy < 0.5) c.vy = 0;  // quique pequeno demais: parou
        }
    }
    e.passo++;
}

bool no_chao(const Corpo& c) { return c.y <= 0 && c.vy <= 0; }

Objeto* achar(Estado& e, const std::string& nome) {
    for (Objeto& o : e.objetos)
        if (o.nome == nome) return &o;
    return nullptr;
}

namespace {
struct Fnv {
    uint64_t h = 1469598103934665603ull;
    void bytes(const void* p, size_t n) {
        auto* b = static_cast<const unsigned char*>(p);
        for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 1099511628211ull;
    }
    void num(double d) { bytes(&d, sizeof d); }
};
}  // namespace

uint64_t impressao(const Estado& e) {
    Fnv f;
    f.bytes(&e.passo, sizeof e.passo);
    f.bytes(&e.sorteio.s, sizeof e.sorteio.s);
    for (const Objeto& o : e.objetos) {
        f.bytes(o.nome.data(), o.nome.size());
        f.num(o.corpo.x); f.num(o.corpo.y); f.num(o.corpo.vx); f.num(o.corpo.vy);
    }
    return f.h;
}
