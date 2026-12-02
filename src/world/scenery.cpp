#include "world/scenery.hpp"

#include "geometry/mesh_builder.hpp"
#include "world/palette.hpp"

#include <cmath>
#include <glm/common.hpp>
#include <random>

namespace castle {

namespace {

class Placement {
  public:
    Placement(const TerrainShape &terrain, const SceneryLayout &layout)
        : terrain_(terrain), layout_(layout), random_(layout.seed) {}

    glm::vec3 next() {
        std::uniform_real_distribution<float> coordinate(-terrain_.extent * 0.92f, terrain_.extent * 0.92f);
        while (true) {
            float x = coordinate(random_);
            float z = coordinate(random_);
            if (allowed(x, z)) {
                return {x, terrain_.height(x, z), z};
            }
        }
    }

    float uniform(float low, float high) {
        return std::uniform_real_distribution<float>(low, high)(random_);
    }

  private:
    bool allowed(float x, float z) const {
        return terrain_.distanceFromCenter(x, z) > layout_.clearing &&
               !(std::abs(x) < terrain_.roadHalfWidth + 2.5f && z > 0.0f);
    }

    const TerrainShape &terrain_;
    const SceneryLayout &layout_;
    std::mt19937 random_;
};

void pineTree(MeshBuilder &mesh, const glm::vec3 &base, float scale, float shade) {
    std::size_t first = mesh.vertexCount();
    Surface needles = palette::pine;
    needles.color *= shade;
    mesh.cylinder(placeOnGround(base - glm::vec3(0.0f, 0.3f, 0.0f), glm::vec3(0.45f, 2.2f, 0.45f) * scale), 8,
                  palette::bark);
    float y = 1.3f * scale;
    float radius = 3.2f * scale;
    for (int tier = 0; tier < 3; ++tier) {
        float height = 3.0f * scale;
        mesh.cone(placeOnGround(base + glm::vec3(0.0f, y, 0.0f), {radius, height, radius}), 12, needles);
        y += height * 0.55f;
        radius *= 0.72f;
    }
    float crown = y;
    mesh.setSway(first, [&](const glm::vec3 &point) {
        float height = (point.y - base.y) / crown;
        return height * height;
    });
}

void boulder(MeshBuilder &mesh, const glm::vec3 &base, float size, float yaw) {
    mesh.box(
        placeOnGround(base - glm::vec3(0.0f, 0.4f * size, 0.0f), glm::vec3(1.4f, 1.0f, 1.1f) * size, yaw),
        palette::rock);
    mesh.box(placeOnGround(base + glm::vec3(0.3f * size, 0.0f, 0.2f * size),
                           glm::vec3(0.8f, 0.9f, 0.7f) * size, yaw + 0.7f),
             palette::rock);
}

}

MeshData buildScenery(const TerrainShape &terrain, const SceneryLayout &layout) {
    MeshBuilder mesh;
    Placement placement(terrain, layout);
    for (int i = 0; i < layout.trees; ++i) {
        glm::vec3 base = placement.next();
        pineTree(mesh, base, placement.uniform(0.7f, 1.35f), placement.uniform(0.8f, 1.15f));
    }
    for (int i = 0; i < layout.rocks; ++i) {
        glm::vec3 base = placement.next();
        boulder(mesh, base, placement.uniform(0.5f, 1.4f), placement.uniform(0.0f, 6.28f));
    }
    return mesh.take();
}

}
