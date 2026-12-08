#pragma once
#include "world.h"
#include <memory>
#include <string>
#include <vector>

// Caixa de sound (miniaudio). Unica porta de entrada para ele: nada fora de audio.cpp inclui o miniaudio.
// Sem caixa de sound (ou nos testes): abrir() devolve o motivo e tocar() nao faz nada.
class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    std::string open();  // vazio se abriu
    // Troca as receitas (partida nova): para tudo, gera os sons e comeca os que repetem.
    void recipes(const std::vector<SoundRecipe>& r);
    void play(const std::string& name);
    void master_volume(float v);  // 0 a 1

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};
