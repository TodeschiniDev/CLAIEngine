#include "matematica.h"
#include <cmath>
#include <cstdint>
#include <limits>

// Regras: nada de std::sin/exp/log/pow. Permitidos: + - * / sqrt nearbyint frexp ldexp floor
// (todos exatos ou de resultado unico pelo IEEE 754). Constantes de reducao como no fdlibm.
namespace {

const double NAN_ = std::numeric_limits<double>::quiet_NaN();
const double INF = std::numeric_limits<double>::infinity();
const double DOIS_SOBRE_PI = 6.36619772367581382433e-01;
const double PI_2_A = 1.57079632673412561417e+00;  // pi/2 em duas partes
const double PI_2_B = 6.07710050650619224932e-11;
const double LN2_A = 6.93147180369123816490e-01;   // ln 2 em duas partes
const double LN2_B = 1.90821492927058770002e-10;
const double RAIZ_MEIO = 7.07106781186547524401e-01;

// Polinomios de Taylor em Horner para |r| <= pi/4.
double sen_curto(double r) {
    double r2 = r * r, p = 1.0 / 355687428096000.0;  // 1/17!
    const double c[] = {-1.0 / 1307674368000.0, 1.0 / 6227020800.0, -1.0 / 39916800.0, 1.0 / 362880.0,
                        -1.0 / 5040.0,           1.0 / 120.0,        -1.0 / 6.0};
    for (double k : c) p = p * r2 + k;
    return r + r * r2 * p;
}

double cos_curto(double r) {
    double r2 = r * r, p = 1.0 / 6402373705728000.0;  // 1/18!
    const double c[] = {-1.0 / 20922789888000.0, 1.0 / 87178291200.0, -1.0 / 479001600.0, 1.0 / 3628800.0,
                        -1.0 / 40320.0,          1.0 / 720.0,         -1.0 / 24.0,        0.5};
    for (double k : c) p = p * r2 + k;
    return 1.0 - r2 * p;  // p ja inclui 1/2 - r2/24 + ...
}

// Reduz x para r em [-pi/4, pi/4] e o quadrante (0..3).
double reduzir(double x, int& quadrante) {
    double k = std::nearbyint(x * DOIS_SOBRE_PI);
    quadrante = int(int64_t(k) & 3);
    return (x - k * PI_2_A) - k * PI_2_B;
}

}  // namespace

namespace mat {

double sen(double x) {
    if (!std::isfinite(x)) return NAN_;
    int q;
    double r = reduzir(x, q);
    switch (q) {
        case 0: return sen_curto(r);
        case 1: return cos_curto(r);
        case 2: return -sen_curto(r);
        default: return -cos_curto(r);
    }
}

double cos(double x) {
    if (!std::isfinite(x)) return NAN_;
    int q;
    double r = reduzir(x, q);
    switch (q) {
        case 0: return cos_curto(r);
        case 1: return -sen_curto(r);
        case 2: return -cos_curto(r);
        default: return sen_curto(r);
    }
}

double tan(double x) { return sen(x) / cos(x); }

double atan(double x) {
    if (std::isnan(x)) return x;
    bool negativo = x < 0, invertido = false;
    if (negativo) x = -x;
    if (x > 1) { x = 1 / x; invertido = true; }
    // Duas reducoes de meio angulo: atan(x) = 2 atan(x / (1 + sqrt(1 + x^2))). Fica |x| <= 0,2.
    for (int i = 0; i < 2; i++) x = x / (1 + std::sqrt(1 + x * x));
    double x2 = x * x, p = 0;
    for (int n = 12; n >= 1; n--) p = p * x2 + ((n % 2) ? -1.0 : 1.0) / (2 * n + 1);
    double r = 4 * (x + x * x2 * p);
    if (invertido) r = PI / 2 - r;
    return negativo ? -r : r;
}

double atan2(double y, double x) {
    if (std::isnan(x) || std::isnan(y)) return NAN_;
    if (x > 0) return atan(y / x);
    if (x < 0) return atan(y / x) + (y >= 0 ? PI : -PI);
    if (y > 0) return PI / 2;
    if (y < 0) return -PI / 2;
    return 0;
}

double asen(double x) {
    if (!(x >= -1 && x <= 1)) return NAN_;
    return atan2(x, std::sqrt((1 - x) * (1 + x)));
}

double acos(double x) {
    if (!(x >= -1 && x <= 1)) return NAN_;
    return atan2(std::sqrt((1 - x) * (1 + x)), x);
}

double exp(double x) {
    if (std::isnan(x)) return x;
    if (x > 709.78) return INF;
    if (x < -745.2) return 0;
    double k = std::nearbyint(x * (1 / 6.93147180559945309417e-01));
    double r = (x - k * LN2_A) - k * LN2_B;  // |r| <= ln2/2
    // Taylor ate r^14 em Horner: 1 + r(1 + r/2(1 + r/3(...)))
    double p = 1;
    for (int n = 14; n >= 1; n--) p = 1 + p * r / n;
    return std::ldexp(p, int(k));
}

double log(double x) {
    if (std::isnan(x) || x < 0) return NAN_;
    if (x == 0) return -INF;
    if (std::isinf(x)) return x;
    int e;
    double m = std::frexp(x, &e);  // m em [0,5; 1)
    if (m < RAIZ_MEIO) { m *= 2; e--; }
    double s = (m - 1) / (m + 1), s2 = s * s, p = 0;  // |s| <= 0,172
    for (int n = 11; n >= 1; n--) p = p * s2 + 1.0 / (2 * n + 1);
    double serie = 2 * (s + s * s2 * p);
    return e * LN2_A + (serie + e * LN2_B);
}

double pot(double a, double b) {
    if (b == 0) return 1;
    if (std::isnan(a) || std::isnan(b)) return NAN_;
    if (b == 0.5) return a < 0 ? NAN_ : std::sqrt(a);
    bool inteiro = std::floor(b) == b;
    if (inteiro && std::fabs(b) <= 1024) {
        // Quadrados sucessivos: so multiplicacoes.
        double base = a, r = 1;
        int64_t n = int64_t(std::fabs(b));
        while (n) {
            if (n & 1) r *= base;
            base *= base;
            n >>= 1;
        }
        return b < 0 ? 1 / r : r;
    }
    if (a == 0) return b > 0 ? 0 : INF;
    if (a < 0) {
        if (!inteiro) return NAN_;
        double r = exp(b * log(-a));
        return std::fmod(b, 2.0) != 0 ? -r : r;
    }
    return exp(b * log(a));
}

}  // namespace mat

double clai_pow(double a, double b) { return mat::pot(a, b); }
