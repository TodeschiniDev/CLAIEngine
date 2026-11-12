#pragma once
#include "mundo.h"
#include <vector>

// Gera o som de uma receita (amostras de -1 a 1, um canal). Sem caixa de som: testavel sozinho.
constexpr int TAXA_SOM = 48000;  // amostras por segundo
std::vector<float> sintetizar(const ReceitaSom& r, int taxa = TAXA_SOM);
double volume_medio(const std::vector<float>& a);  // raiz da media dos quadrados (para os testes)
