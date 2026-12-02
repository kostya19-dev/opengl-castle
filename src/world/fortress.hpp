#pragma once

#include "geometry/mesh_data.hpp"

#include <glm/vec2.hpp>

namespace castle {

struct FortressLayout {
    float halfSize = 14.0f;
    float wallHeight = 6.0f;
    float wallThickness = 1.6f;
    float towerRadius = 2.6f;
    float towerHeight = 10.0f;
    float gateWidth = 4.0f;
    float gatehouseHeight = 9.0f;
    glm::vec2 keepCenter{0.0f, -4.0f};
    float keepSize = 9.0f;
    float keepHeight = 15.0f;
    float bridgeLength = 9.5f;

    float gatehouseOffset() const {
        return gateWidth * 0.5f + 1.7f;
    }
};

MeshData buildFortress(const FortressLayout &layout);

}
