// Iluminacao no formato que o shader de fragmento espera (uso interno de video.cpp).
#pragma once
#include "video.h"

// Uniformes do fragmento (std140: so vec4). Ver shaders/cena.frag.
struct UniformesLuz {
    float ceu[4], geral[4], nevoa[4], info[4], olho[4];
    float pontos[16][4];
    float farol[3][4];
    float borda[2][4];
};

inline UniformesLuz preparar_luz(const Iluminacao& l, const float olho[3]) {
    UniformesLuz u{};
    for (int i = 0; i < 3; i++) u.ceu[i] = l.ceu[i], u.nevoa[i] = l.nevoa[i], u.olho[i] = olho[i];
    u.geral[0] = l.luz_geral, u.geral[1] = l.sol, u.geral[2] = l.nevoa_inicio, u.geral[3] = l.nevoa_fim;
    u.info[0] = float(l.n_pontos), u.info[1] = l.tem_farol ? 1.0f : 0.0f;
    for (int k = 0; k < l.n_pontos && k < 8; k++) {
        const Iluminacao::Ponto& q = l.pontos[k];
        for (int i = 0; i < 3; i++) u.pontos[2 * k][i] = q.pos[i], u.pontos[2 * k + 1][i] = q.cor[i];
        u.pontos[2 * k][3] = q.alcance, u.pontos[2 * k + 1][3] = q.intensidade;
        u.borda[k / 4][k % 4] = q.borda;
    }
    for (int i = 0; i < 3; i++) u.farol[0][i] = l.farol_pos[i], u.farol[1][i] = l.farol_dir[i], u.farol[2][i] = l.farol_cor[i];
    u.farol[0][3] = l.farol_alcance, u.farol[1][3] = l.farol_cos, u.farol[2][3] = l.farol_intensidade;
    return u;
}

