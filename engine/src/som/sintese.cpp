#include "sintese.h"
#include <cmath>
#include <cstdint>

namespace {

constexpr double PI = 3.14159265358979323846;

// Ruido branco com semente fixa (o mesmo som em toda maquina; nao entra na simulacao).
struct Chiado {
    uint64_t s = 0x9E3779B97F4A7C15ull;
    float proximo() {
        s ^= s << 13, s ^= s >> 7, s ^= s << 17;
        return float(double(s >> 11) / double(1ull << 53) * 2 - 1);
    }
};

}  // namespace

std::vector<float> sintetizar(const ReceitaSom& r, int taxa) {
    const size_t n = size_t(r.duracao * taxa);
    std::vector<float> a(n);
    if (r.tipo == "tom") {
        for (size_t i = 0; i < n; i++) {
            double t = double(i) / taxa;
            double env = std::fmin(1.0, t / std::fmax(r.ataque, 1e-4)) * std::exp(-5 * t / r.duracao);
            a[i] = float(std::sin(2 * PI * r.frequencia * t) * env * r.volume);
        }
        return a;
    }
    // Ruido abafado: filtro simples (quanto mais "suave", mais grave). Normaliza e aplica o envelope.
    Chiado c;
    const size_t f = r.repetir ? size_t(taxa / 2) : 0;  // meio segundo extra para emendar o laco sem estalo
    std::vector<double> b(n + f);
    double y = 0, soma = 0;
    for (double& v : b) y += (1 - r.suave) * (c.proximo() - y), v = y, soma += y * y;
    const double norma = soma > 0 ? 1 / std::sqrt(soma / double(b.size())) * 0.3 : 0;
    for (size_t i = 0; i < f && i < n; i++) {  // fim do trecho extra se mistura ao comeco
        double k = double(i) / double(f);
        b[i] = b[i] * k + b[n + i] * (1 - k);
    }
    for (size_t i = 0; i < n; i++) {
        double t = double(i) / taxa, env = 1;
        if (!r.repetir) env = std::fmin(1.0, t / std::fmax(r.ataque, 1e-4)) * std::pow(1 - double(i) / double(n), 2);
        a[i] = float(std::fmax(-1.0, std::fmin(1.0, b[i] * norma * env * r.volume)));
    }
    return a;
}

double volume_medio(const std::vector<float>& a) {
    double s = 0;
    for (float v : a) s += double(v) * v;
    return a.empty() ? 0 : std::sqrt(s / double(a.size()));
}
