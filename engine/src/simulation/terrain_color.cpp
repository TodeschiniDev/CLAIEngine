// Color of the ground (as drawn) at a point and around it: the light the ground throws back up.
#include <cmath>

#include "terrain.h"

void ground_color(const TerrainConfig& c, double x, double z, float out[3]) {
    const double y = terrain_height(c, x, z);
    const float* tone = c.color;
    if (c.roads && on_road(*c.roads, x, z)) tone = TERRAIN_STREET;
    else if (y < 0) tone = TERRAIN_SEA;
    else if (y < 2.6) tone = TERRAIN_SAND;
    else {  // steep: bare rock (the same slope rule as the drawing, over 1 m)
        const double dx = (terrain_height(c, x + 1, z) - terrain_height(c, x - 1, z)) / 2;
        const double dz = (terrain_height(c, x, z + 1) - terrain_height(c, x, z - 1)) / 2;
        if (1 / std::sqrt(dx * dx + 1 + dz * dz) < 0.78) tone = TERRAIN_ROCK;
    }
    for (int k = 0; k < 3; k++) out[k] = tone[k];
}

void ground_color_around(const TerrainConfig& c, double x, double z, double radius, float out[3]) {
    double sum[3] = {0, 0, 0};
    for (int j = -2; j <= 2; j++)
        for (int i = -2; i <= 2; i++) {
            float one[3];
            ground_color(c, x + i * radius / 2, z + j * radius / 2, one);
            for (int k = 0; k < 3; k++) sum[k] += one[k];
        }
    for (int k = 0; k < 3; k++) out[k] = float(sum[k] / 25);
}
