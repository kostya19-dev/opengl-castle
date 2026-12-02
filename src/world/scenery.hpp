#pragma once

#include "geometry/mesh_data.hpp"
#include "world/terrain.hpp"

#include <cstdint>

namespace castle {

struct SceneryLayout {
    int trees = 140;
    int rocks = 26;
    float clearing = 30.0f;
    std::uint32_t seed = 1337;
};

MeshData buildScenery(const TerrainShape &terrain, const SceneryLayout &layout);

}
