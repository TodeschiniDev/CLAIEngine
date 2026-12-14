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
    // left, right: how loud in each ear; dull: 0 = as it is, near 1 = only the low notes pass (far away); delay: s.
    void play(const std::string& name, float left = 1, float right = 1, float dull = 0, float delay = 0);
    void master_volume(float v);  // 0 a 1

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

// How a sound from 'at' reaches who stands at 'ear' looking along 'yaw' (View): louder on its side, softer, duller
// and later with distance. Half as loud at 'reach' meters.
struct Heard { float left = 1, right = 1, dull = 0, delay = 0; };
Heard heard(const Vector3& at, const float ear[3], float yaw, double reach);
// Plays what the match asked for (and forgets it). quiet: only forgets (the editor playing steps again).
void play_sounds(Audio& audio, World& w, const float ear[3], float yaw, bool quiet);
