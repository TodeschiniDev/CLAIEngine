#pragma once
#include <cmath>

// Matriz 4x4 em colunas (como o GLSL espera). So para imagem: nao entra na simulacao.
struct Mat4 {
    float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

    Mat4 operator*(const Mat4& b) const {
        Mat4 r;
        for (int c = 0; c < 4; c++)
            for (int l = 0; l < 4; l++) {
                float s = 0;
                for (int k = 0; k < 4; k++) s += m[k * 4 + l] * b.m[c * 4 + k];
                r.m[c * 4 + l] = s;
            }
        return r;
    }

    // Profundidade de 0 a 1 (como Vulkan/D3D); camera olhando para -Z.
    static Mat4 perspectiva(float fovy, float aspecto, float perto, float longe) {
        Mat4 r;
        float f = 1.0f / std::tan(fovy / 2);
        r.m[0] = f / aspecto;
        r.m[5] = f;
        r.m[10] = longe / (perto - longe);
        r.m[11] = -1;
        r.m[14] = perto * longe / (perto - longe);
        r.m[15] = 0;
        return r;
    }

    static Mat4 olhar_para(const float olho[3], const float alvo[3]) {
        float f[3] = {alvo[0] - olho[0], alvo[1] - olho[1], alvo[2] - olho[2]};
        normalizar(f);
        float cima[3] = {0, 1, 0}, s[3], u[3];
        cruz(f, cima, s);
        normalizar(s);
        cruz(s, f, u);
        Mat4 r;
        for (int i = 0; i < 3; i++) r.m[i * 4] = s[i], r.m[i * 4 + 1] = u[i], r.m[i * 4 + 2] = -f[i];
        r.m[12] = -(s[0] * olho[0] + s[1] * olho[1] + s[2] * olho[2]);
        r.m[13] = -(u[0] * olho[0] + u[1] * olho[1] + u[2] * olho[2]);
        r.m[14] = f[0] * olho[0] + f[1] * olho[1] + f[2] * olho[2];
        return r;
    }

    static Mat4 giro_y(float a) {
        Mat4 r;
        r.m[0] = std::cos(a), r.m[8] = std::sin(a), r.m[2] = -std::sin(a), r.m[10] = std::cos(a);
        return r;
    }

private:
    static void normalizar(float v[3]) {
        float n = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        v[0] /= n, v[1] /= n, v[2] /= n;
    }
    static void cruz(const float a[3], const float b[3], float r[3]) {
        r[0] = a[1] * b[2] - a[2] * b[1], r[1] = a[2] * b[0] - a[0] * b[2], r[2] = a[0] * b[1] - a[1] * b[0];
    }
};

// Camera em volta do modelo: angulo (radianos) gira o modelo; olho e alvo fixos.
struct Camera {
    float olho[3] = {0, 1.6f, 4.2f};
    float alvo[3] = {0, 1.1f, 0};
    float giro = 0;
};
