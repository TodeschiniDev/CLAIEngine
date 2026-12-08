#pragma once

// Matematica propria: so soma, subtracao, multiplicacao, divisao e raiz (exatas pelo padrao IEEE),
// entao o resultado e identico em qualquer sistema. As da biblioteca do sistema (std::sin...) nao sao.
namespace mat {

constexpr double PI = 3.14159265358979311600e+00;

double sin(double x);
double cos(double x);
double tan(double x);
double atan(double x);
double atan2(double y, double x);
double asin(double x);
double acos(double x);
double exp(double x);
double log(double x);
double power(double base, double exponent);

}  // namespace mat

// Usada pelo operador ^ do Lua (ver lua_config.h).
double clai_pow(double a, double b);
