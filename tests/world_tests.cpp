#include "check.hpp"
#include "world/world.hpp"

#include <algorithm>
#include <cmath>

using namespace castle;

namespace {

bool indicesValid(const MeshData &mesh) {
    return mesh.indices.size() % 3 == 0 &&
           std::all_of(mesh.indices.begin(), mesh.indices.end(),
                       [&](std::uint32_t index) { return index < mesh.vertices.size(); });
}

}

int main() {
    WorldSettings settings;
    const TerrainShape &terrain = settings.terrain;
    const FortressLayout &layout = settings.fortress;
    return check::run({
        {"courtyard is flat and moat holds water",
         [&] {
             check::that(std::abs(terrain.height(0.0f, 0.0f)) < 1e-4f, "courtyard is not flat");
             float middle = (terrain.moatInner + terrain.moatOuter) * 0.5f;
             check::that(terrain.height(middle, 0.0f) < terrain.waterLevel - 0.5f, "moat is too shallow");
             check::that(terrain.height(0.0f, -middle) < terrain.waterLevel - 0.5f, "moat is not closed");
         }},
        {"fortress stays inside the moat except the bridge",
         [&] {
             MeshData fortress = buildFortress(layout);
             check::that(!fortress.empty() && indicesValid(fortress), "fortress mesh is broken");
             for (const Vertex &vertex : fortress.vertices) {
                 bool bridge =
                     std::abs(vertex.position.x) < layout.gateWidth && vertex.position.z > layout.halfSize;
                 bool inside =
                     terrain.distanceFromCenter(vertex.position.x, vertex.position.z) < terrain.moatInner;
                 check::that(bridge || inside, "fortress reaches into the moat");
             }
         }},
        {"drawbridge crosses the moat",
         [&] {
             float bridgeEnd = layout.halfSize + 2.1f + layout.bridgeLength;
             check::that(bridgeEnd > terrain.moatOuter, "bridge ends in the water");
         }},
        {"water lies only over the moat",
         [&] {
             MeshData water = buildWater(terrain, 1.0f);
             check::that(!water.empty() && indicesValid(water), "water mesh is broken");
             for (std::uint32_t index : water.indices) {
                 const Vertex &vertex = water.vertices[index];
                 float distance = terrain.distanceFromCenter(vertex.position.x, vertex.position.z);
                 check::that(distance > terrain.moatInner - 2.5f && distance < terrain.moatOuter + 2.5f,
                             "water outside the moat");
                 check::that(vertex.position.y == terrain.waterLevel, "water is not level");
             }
         }},
        {"scenery keeps the clearing and road free",
         [&] {
             MeshData scenery = buildScenery(terrain, settings.scenery);
             for (const Vertex &vertex : scenery.vertices) {
                 float distance = terrain.distanceFromCenter(vertex.position.x, vertex.position.z);
                 check::that(distance > settings.scenery.clearing - 5.0f, "tree inside the clearing");
             }
         }},
        {"only cloth and crowns move in the wind",
         [&] {
             World world = buildWorld(settings);
             float bannerTip = 0.0f;
             float crownTip = 0.0f;
             for (const Vertex &vertex : world.solid.vertices) {
                 auto material = static_cast<Material>(static_cast<int>(vertex.material));
                 check::that(vertex.sway >= 0.0f && vertex.sway <= 1.0f, "sway out of range");
                 if (material == Material::Stone || material == Material::Roof ||
                     material == Material::Grass) {
                     check::that(vertex.sway == 0.0f, "static geometry sways");
                 }
                 if (material == Material::Banner) {
                     bannerTip = std::max(bannerTip, vertex.sway);
                 }
                 if (material == Material::Foliage) {
                     crownTip = std::max(crownTip, vertex.sway);
                 }
             }
             check::that(bannerTip > 0.9f, "flags do not flutter");
             check::that(crownTip > 0.9f, "trees do not bend");
         }},
        {"flags stay attached to their poles",
         [&] {
             MeshData fortress = buildFortress(layout);
             float poleSide = 1.0f;
             for (const Vertex &vertex : fortress.vertices) {
                 if (static_cast<Material>(static_cast<int>(vertex.material)) == Material::Banner) {
                     poleSide = std::min(poleSide, vertex.sway);
                 }
             }
             check::that(poleSide < 0.1f, "flag edge at the pole moves");
         }},
        {"scenery is deterministic",
         [&] {
             MeshData first = buildScenery(terrain, settings.scenery);
             MeshData second = buildScenery(terrain, settings.scenery);
             check::that(first.vertices.size() == second.vertices.size(), "different vertex count");
             check::that(first.vertices.back().position == second.vertices.back().position,
                         "different layout");
         }},
        {"world combines all parts",
         [&] {
             World world = buildWorld(settings);
             check::that(indicesValid(world.solid) && indicesValid(world.water), "world indices are broken");
             check::that(world.bounds.max.y > layout.keepHeight, "keep is missing from the bounds");
             check::that(world.waterLevel == terrain.waterLevel, "water level was not forwarded");
         }},
    });
}
