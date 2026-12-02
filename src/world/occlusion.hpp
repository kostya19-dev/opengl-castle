#pragma once

#include "geometry/mesh_data.hpp"
#include "world/terrain.hpp"

#include <vector>

namespace castle {

struct OcclusionSettings {
    float cellSize = 0.5f;
    int directions = 12;
    float reach = 9.0f;
    float strength = 0.85f;
};

class HeightField {
  public:
    HeightField(const TerrainShape &terrain, float cellSize);

    void rasterize(const MeshData &mesh);
    float at(float x, float z) const;
    float ground(float x, float z) const {
        return terrain_.height(x, z);
    }

  private:
    float &cell(int column, int row);
    void raiseTriangle(const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c);

    const TerrainShape &terrain_;
    float origin_;
    float cellSize_;
    int cells_;
    std::vector<float> heights_;
};

float occlusionAt(const HeightField &field, const glm::vec3 &position, const glm::vec3 &normal,
                  const OcclusionSettings &settings);
void bakeOcclusion(MeshData &mesh, const TerrainShape &terrain, const OcclusionSettings &settings);

}
