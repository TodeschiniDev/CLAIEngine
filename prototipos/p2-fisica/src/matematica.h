#pragma once

// Matematica propria: so soma, subtracao, multiplicacao, divisao e raiz (exatas pelo padrao IEEE),
// entao o resultado e identico em qualquer sistema. As da biblioteca do sistema (std::sin...) nao sao.
namespace mat {

constexpr double PI = 3.14159265358979311600e+00;

double sen(double x);
double cos(double x);
double tan(double x);
double atan(double x);
double atan2(double y, double x);
double asen(double x);
double acos(double x);
double exp(double x);
double log(double x);
double pot(double base, double expoente);

}  // namespace mat

// Usada pelo operador ^ do Lua (ver lua_ajuste.h).
double clai_pow(double a, double b);
