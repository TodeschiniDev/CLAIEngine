#pragma once
#include <cmath>

// 4x4 column-major matrix (as GLSL expects). Graphics only: not in the simulation.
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
    static Mat4 perspective(float fovy, float aspect, float nearby, float distant) {
        Mat4 r;
        float f = 1.0f / std::tan(fovy / 2);
        r.m[0] = f / aspect, r.m[5] = f;
        r.m[10] = distant / (nearby - distant), r.m[11] = -1;
        r.m[14] = nearby * distant / (nearby - distant), r.m[15] = 0;
        return r;
    }

    // Parallel view (the sun's): 'half' meters to each side, depth from 'nearby' to 'distant' (0 to 1).
    static Mat4 orthographic(float half, float nearby, float distant) {
        Mat4 r;
        r.m[0] = r.m[5] = 1 / half;
        r.m[10] = 1 / (nearby - distant), r.m[14] = nearby / (nearby - distant);
        return r;
    }

    static Mat4 look_at(const float eye[3], const float target[3]) {
        float f[3] = {target[0] - eye[0], target[1] - eye[1], target[2] - eye[2]};
        normalize(f);
        float up[3] = {0, 1, 0}, s[3], u[3];
        cross(f, up, s);
        normalize(s);
        cross(s, f, u);
        Mat4 r;
        for (int i = 0; i < 3; i++) r.m[i * 4] = s[i], r.m[i * 4 + 1] = u[i], r.m[i * 4 + 2] = -f[i];
        r.m[12] = -(s[0] * eye[0] + s[1] * eye[1] + s[2] * eye[2]);
        r.m[13] = -(u[0] * eye[0] + u[1] * eye[1] + u[2] * eye[2]);
        r.m[14] = f[0] * eye[0] + f[1] * eye[1] + f[2] * eye[2];
        return r;
    }

    // The most it stretches anything: its longest side (a long thin wall is as big as it is long, whichever side that is).
    float longest() const {
        float most = 0;
        for (int c = 0; c < 3; c++) most = std::fmax(most, m[c * 4] * m[c * 4] + m[c * 4 + 1] * m[c * 4 + 1] + m[c * 4 + 2] * m[c * 4 + 2]);
        return std::sqrt(most);
    }

    // Posicao + rotacao (quaternio x,y,z,w) + escala uniforme.
    static Mat4 object(const float p[3], const float q[4], float scale) {
        float x = q[0], y = q[1], z = q[2], w = q[3];
        Mat4 r;
        r.m[0] = (1 - 2 * (y * y + z * z)) * scale, r.m[1] = 2 * (x * y + z * w) * scale, r.m[2] = 2 * (x * z - y * w) * scale;
        r.m[4] = 2 * (x * y - z * w) * scale, r.m[5] = (1 - 2 * (x * x + z * z)) * scale, r.m[6] = 2 * (y * z + x * w) * scale;
        r.m[8] = 2 * (x * z + y * w) * scale, r.m[9] = 2 * (y * z - x * w) * scale, r.m[10] = (1 - 2 * (x * x + y * y)) * scale;
        r.m[12] = p[0], r.m[13] = p[1], r.m[14] = p[2];
        return r;
    }

private:
    static void normalize(float v[3]) {
        float n = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        v[0] /= n, v[1] /= n, v[2] /= n;
    }
    static void cross(const float a[3], const float b[3], float r[3]) {
        r[0] = a[1] * b[2] - a[2] * b[1], r[1] = a[2] * b[0] - a[0] * b[2], r[2] = a[0] * b[1] - a[1] * b[0];
    }
};

// Camera orbiting a target. Turn and tilt in radians.
constexpr float FIELD_OF_VIEW = 0.8f;  // vertical, radians (the camera of every frame)

struct View {
    float target[3] = {0, 1.5f, 0};
    float distance = 16;
    float yaw = 0.6f;
    float tilt = 0.45f;
    // An opening in the pieces marked 'cut' (DrawItem) where they hide what is at 'cut_at': 0 = none, 1 = open;
    // half sizes in meters there, soft border (camera_rig.h).
    float cut = 0, cut_at[3] = {0, 0, 0}, cut_wide = 1, cut_tall = 1;
    float solid = 1;  // what is marked 'ghost' (the followed character): 1 = solid, less = see-through, 0 = not drawn

    void eye(float r[3]) const {
        r[0] = target[0] + distance * std::cos(tilt) * std::sin(yaw);
        r[1] = target[1] + distance * std::sin(tilt);
        r[2] = target[2] + distance * std::cos(tilt) * std::cos(yaw);
    }

    // Ray from the eye through pixel (x, y) of a width x height picture: 'dir' has length 1.
    void ray(float x, float y, int width, int height, float from[3], float dir[3]) const {
        eye(from);
        float f[3] = {target[0] - from[0], target[1] - from[1], target[2] - from[2]};
        auto unit = [](float v[3]) {
            const float n = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            for (int i = 0; i < 3; i++) v[i] /= n;
        };
        unit(f);
        float s[3] = {-f[2], 0, f[0]};  // forward x up
        unit(s);
        const float u[3] = {s[1] * f[2] - s[2] * f[1], s[2] * f[0] - s[0] * f[2], s[0] * f[1] - s[1] * f[0]};
        const float half = std::tan(FIELD_OF_VIEW / 2), aspect = float(width) / float(height);
        const float nx = (2 * x / float(width) - 1) * half * aspect, ny = (1 - 2 * y / float(height)) * half;
        for (int i = 0; i < 3; i++) dir[i] = f[i] + s[i] * nx + u[i] * ny;
        unit(dir);
    }

    // The other way: pixel (x, y) where the point p shows in a width x height picture. False: behind the eye.
    bool to_screen(const float p[3], int width, int height, float& x, float& y) const {
        float from[3], dir[3];
        ray(float(width) / 2, float(height) / 2, width, height, from, dir);  // dir = straight ahead
        const float d[3] = {p[0] - from[0], p[1] - from[1], p[2] - from[2]};
        const float ahead = d[0] * dir[0] + d[1] * dir[1] + d[2] * dir[2];
        if (ahead <= 0.01f) return false;
        float s[3] = {-dir[2], 0, dir[0]};
        const float n = std::sqrt(s[0] * s[0] + s[2] * s[2]);
        s[0] /= n, s[2] /= n;
        const float u[3] = {s[1] * dir[2] - s[2] * dir[1], s[2] * dir[0] - s[0] * dir[2], s[0] * dir[1] - s[1] * dir[0]};
        const float half = std::tan(FIELD_OF_VIEW / 2), aspect = float(width) / float(height);
        const float nx = (d[0] * s[0] + d[2] * s[2]) / (ahead * half * aspect), ny = (d[0] * u[0] + d[1] * u[1] + d[2] * u[2]) / (ahead * half);
        x = (nx + 1) / 2 * float(width), y = (1 - ny) / 2 * float(height);
        return true;
    }
};
