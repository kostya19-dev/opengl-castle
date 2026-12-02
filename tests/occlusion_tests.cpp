#include "check.hpp"
#include "world/fortress.hpp"
#include "world/occlusion.hpp"

using namespace castle;

int main() {
    TerrainShape terrain;
    FortressLayout layout;
    OcclusionSettings settings;
    HeightField field(terrain, settings.cellSize);
    field.rasterize(buildFortress(layout));
    glm::vec3 up{0.0f, 1.0f, 0.0f};
    float outerFace = -layout.halfSize - layout.wallThickness * 0.5f;
    auto ground = [&](float x, float z) { return glm::vec3(x, terrain.height(x, z), z); };
    float meadow = occlusionAt(field, ground(0.0f, -29.0f), up, settings);

    return check::run({
        {"open meadow is unoccluded", [&] { check::that(meadow > 0.97f, std::to_string(meadow)); }},
        {"ground at the foot of a wall is darker",
         [&] {
             float foot = occlusionAt(field, ground(outerFace - 0.3f, 5.0f), up, settings);
             check::that(foot < meadow - 0.2f, std::to_string(foot));
         }},
        {"enclosed courtyard is darker than the meadow",
         [&] {
             float courtyard = occlusionAt(field, ground(-7.0f, 6.0f), up, settings);
             check::that(courtyard < meadow - 0.05f, std::to_string(courtyard));
         }},
        {"walls do not shadow themselves",
         [&] {
             glm::vec3 outward{-1.0f, 0.0f, 0.0f};
             float middle =
                 occlusionAt(field, {outerFace, layout.wallHeight * 0.5f, 0.0f}, outward, settings);
             float buried = occlusionAt(field, {outerFace, -0.5f, 0.0f}, outward, settings);
             check::that(middle > 0.9f, "middle " + std::to_string(middle));
             check::that(buried > 0.85f, "buried corner darkens the whole wall " + std::to_string(buried));
         }},
        {"wall corners hidden inside towers stay light",
         [&] {
             glm::vec3 outward{1.0f, 0.0f, 0.0f};
             glm::vec3 corner{layout.halfSize + layout.wallThickness * 0.5f, layout.wallHeight,
                              layout.halfSize};
             float hidden = occlusionAt(field, corner, outward, settings);
             check::that(hidden > 0.8f, std::to_string(hidden));
         }},
        {"baking stores height above the ground",
         [&] {
             MeshData fortress = buildFortress(layout);
             bakeOcclusion(fortress, terrain, settings);
             for (const Vertex &vertex : fortress.vertices) {
                 float expected = vertex.position.y - terrain.height(vertex.position.x, vertex.position.z);
                 check::that(std::abs(vertex.clearance - expected) < 1e-4f, "wrong clearance");
                 check::that(vertex.occlusion >= 0.0f && vertex.occlusion <= 1.0f, "occlusion out of range");
             }
         }},
        {"height field follows walls and terrain",
         [&] {
             check::that(field.at(outerFace + 0.5f, 5.0f) > layout.wallHeight - 0.1f, "wall top missing");
             check::that(std::abs(field.at(0.0f, -29.0f) - terrain.height(0.0f, -29.0f)) < 0.05f,
                         "terrain height lost");
         }},
    });
}
