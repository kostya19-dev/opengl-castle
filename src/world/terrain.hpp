#pragma once

#include "geometry/mesh_data.hpp"

namespace castle {

struct TerrainShape {
    float extent = 90.0f;
    float moatInner = 18.5f;
    float moatOuter = 24.5f;
    float moatDepth = 2.4f;
    float waterLevel = -0.9f;
    float roadHalfWidth = 2.0f;
    float hillsStart = 38.0f;
    float hillsHeight = 7.0f;

    float height(float x, float z) const;
    float distanceFromCenter(float x, float z) const;
    bool insideMoat(float x, float z) const;
    bool onRoad(float x, float z) const;
};

MeshData buildTerrain(const TerrainShape &shape, int resolution);
MeshData buildWater(const TerrainShape &shape, float cellSize);

}
