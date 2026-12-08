#pragma once
#include "world.h"
#include <vector>

// Gera o som de uma receita (amostras de -1 a 1, um canal). Sem caixa de som: testavel sozinho.
constexpr int SAMPLE_RATE = 48000;  // amostras por segundo
std::vector<float> synthesize(const SoundRecipe& r, int rate = SAMPLE_RATE);
double rms(const std::vector<float>& a);  // raiz da media dos quadrados (para os testes)
