#include "synth.h"
#include <cmath>
#include <cstdint>

namespace {

constexpr double PI = 3.14159265358979323846;

// Ruido branco com semente fixa (o mesmo som em toda maquina; nao entra na simulacao).
struct NoiseSource {
    uint64_t s = 0x9E3779B97F4A7C15ull;
    float next() {
        s ^= s << 13, s ^= s >> 7, s ^= s << 17;
        return float(double(s >> 11) / double(1ull << 53) * 2 - 1);
    }
};

}  // namespace

std::vector<float> synthesize(const SoundRecipe& r, int rate) {
    const size_t n = size_t(r.duration * rate);
    std::vector<float> a(n);
    if (r.kind == "tone") {
        for (size_t i = 0; i < n; i++) {
            double t = double(i) / rate;
            double env = std::fmin(1.0, t / std::fmax(r.attack, 1e-4)) * std::exp(-5 * t / r.duration);
            a[i] = float(std::sin(2 * PI * r.frequency * t) * env * r.volume);
        }
        return a;
    }
    // Ruido abafado: filtro simples (quanto mais "suave", mais grave). Normaliza e aplica o envelope.
    NoiseSource c;
    const size_t f = r.loop ? size_t(rate / 2) : 0;  // meio segundo extra para emendar o laco sem estalo
    std::vector<double> b(n + f);
    double y = 0, sum = 0;
    for (double& v : b) y += (1 - r.smooth) * (c.next() - y), v = y, sum += y * y;
    const double norm = sum > 0 ? 1 / std::sqrt(sum / double(b.size())) * 0.3 : 0;
    for (size_t i = 0; i < f && i < n; i++) {  // fim do trecho extra se mistura ao comeco
        double k = double(i) / double(f);
        b[i] = b[i] * k + b[n + i] * (1 - k);
    }
    for (size_t i = 0; i < n; i++) {
        double t = double(i) / rate, env = 1;
        if (!r.loop) env = std::fmin(1.0, t / std::fmax(r.attack, 1e-4)) * std::pow(1 - double(i) / double(n), 2);
        a[i] = float(std::fmax(-1.0, std::fmin(1.0, b[i] * norm * env * r.volume)));
    }
    return a;
}

double rms(const std::vector<float>& a) {
    double s = 0;
    for (float v : a) s += double(v) * v;
    return a.empty() ? 0 : std::sqrt(s / double(a.size()));
}
