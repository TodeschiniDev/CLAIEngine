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
    // New recipes (a new match): stops everything, makes or reads the sounds (files from 'assets'), starts the loops.
    // Returns what could not be read (empty: all well).
    std::string recipes(const std::vector<SoundRecipe>& r, const std::string& assets = "");
    // left, right: how loud in each ear; dull: 0 = as it is, near 1 = only the low notes pass (far away); delay: s.
    void play(const std::string& name, float left = 1, float right = 1, float dull = 0, float delay = 0);

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

// A sound file (wav, mp3, flac) as mono samples at SAMPLE_RATE; empty when it cannot be read.
std::vector<float> read_sound_file(const std::string& path);

// How a sound from 'at' reaches who stands at 'ear' looking along 'yaw' (View): louder on its side, softer, duller
// and later with distance. Half as loud at 'reach' meters.
struct Heard { float left = 1, right = 1, dull = 0, delay = 0; };
Heard heard(const Vector3& at, const float ear[3], float yaw, double reach);
// Plays what the match asked for (and forgets it). quiet: only forgets (the editor playing steps again). Each
// wall (a still thing) between the sound and the ear makes it quieter and duller.
void play_sounds(Audio& audio, World& w, const float ear[3], float yaw, bool quiet);
