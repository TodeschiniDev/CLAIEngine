// A flat thing lying on the terrain (a road's strip, a junction) folded where the ground folds: where its triangles
// would leave the ground under them by more than a little, they are cut along the ground's own triangles.
#pragma once
#include "scene.h"

struct TerrainConfig;

void drape(Mesh& m, const TerrainConfig& ground, double lift);  // lift: how far over the ground it lies
// Height of the ground as drawn (its triangles), at x, z.
double drawn_height(const TerrainConfig& ground, double x, double z);
