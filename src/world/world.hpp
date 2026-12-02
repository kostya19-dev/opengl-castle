#pragma once

#include "geometry/mesh_data.hpp"
#include "world/fortress.hpp"
#include "world/occlusion.hpp"
#include "world/scenery.hpp"
#include "world/terrain.hpp"

namespace castle {

struct WorldSettings {
    TerrainShape terrain;
    FortressLayout fortress;
    SceneryLayout scenery;
    OcclusionSettings occlusion;
    int terrainResolution = 220;
    float waterCellSize = 0.75f;
};

struct World {
    MeshData solid;
    MeshData water;
    Bounds bounds;
    float waterLevel = 0.0f;
};

World buildWorld(const WorldSettings &settings);

}
