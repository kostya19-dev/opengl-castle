#include "world/fortress.hpp"

#include "geometry/mesh_builder.hpp"
#include "world/palette.hpp"

#include <cmath>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>

namespace castle {

namespace {

constexpr int roundSegments = 28;
constexpr float merlonSpacing = 1.3f;
const glm::vec3 merlonSize{0.75f, 0.9f, 0.5f};

glm::vec3 ground(glm::vec2 point, float y) {
    return {point.x, y, point.y};
}

float yawAlong(glm::vec2 direction) {
    return std::atan2(-direction.y, direction.x);
}

float yawFacing(float angle) {
    return std::atan2(std::cos(angle), std::sin(angle));
}

glm::vec2 facingOf(float yaw) {
    return {std::sin(yaw), std::cos(yaw)};
}

glm::vec2 sideOf(float yaw) {
    return {std::cos(yaw), -std::sin(yaw)};
}

class FortressBuilder {
  public:
    FortressBuilder(const FortressLayout &layout, MeshBuilder &mesh) : layout_(layout), mesh_(mesh) {}

    void curtainWalls();
    void cornerTowers();
    void gatehouse();
    void drawbridge();
    void keep();
    void courtyard();

  private:
    void wall(glm::vec2 from, glm::vec2 to);
    void merlonRow(glm::vec2 from, glm::vec2 to, float y);
    void merlonRing(glm::vec2 center, glm::vec2 size, float y);
    void roundTower(glm::vec2 center, float radius, float height, const Surface &banner);
    void arrowSlits(glm::vec2 center, float radius, float height);
    void flag(const glm::vec3 &base, const Surface &banner);
    void keepWindows(glm::vec2 center, float half);
    void house(glm::vec2 center, const glm::vec3 &size, float yaw, const Surface &walls, const Surface &roof);
    void well(glm::vec2 center);

    const FortressLayout &layout_;
    MeshBuilder &mesh_;
};

void FortressBuilder::merlonRow(glm::vec2 from, glm::vec2 to, float y) {
    glm::vec2 direction = to - from;
    float length = glm::length(direction);
    int count = std::max(1, static_cast<int>(length / merlonSpacing));
    float step = length / static_cast<float>(count);
    glm::vec2 along = direction / length;
    for (int i = 0; i < count; ++i) {
        glm::vec2 point = from + along * (step * (static_cast<float>(i) + 0.5f));
        mesh_.box(placeOnGround(ground(point, y), merlonSize, yawAlong(along)), palette::stone);
    }
}

void FortressBuilder::merlonRing(glm::vec2 center, glm::vec2 size, float y) {
    glm::vec2 half = size * 0.5f - glm::vec2(merlonSize.z * 0.5f);
    glm::vec2 corners[] = {center + glm::vec2(-half.x, -half.y), center + glm::vec2(half.x, -half.y),
                           center + glm::vec2(half.x, half.y), center + glm::vec2(-half.x, half.y)};
    for (int i = 0; i < 4; ++i) {
        merlonRow(corners[i], corners[(i + 1) % 4], y);
    }
}

void FortressBuilder::wall(glm::vec2 from, glm::vec2 to) {
    glm::vec2 direction = to - from;
    float length = glm::length(direction);
    glm::vec2 along = direction / length;
    glm::vec2 middle = (from + to) * 0.5f;
    glm::vec2 outward{-along.y, along.x};
    if (glm::dot(outward, middle) < 0.0f) {
        outward = -outward;
    }
    float yaw = yawAlong(along);
    float thickness = layout_.wallThickness;
    float height = layout_.wallHeight;
    mesh_.box(placeOnGround(ground(middle, -0.5f), {length, height + 0.5f, thickness}, yaw), palette::stone);
    mesh_.box(placeOnGround(ground(middle, -0.5f), {length, 1.5f, thickness + 0.5f}, yaw),
              palette::darkStone);
    glm::vec2 parapet = outward * (thickness * 0.5f - merlonSize.z * 0.5f);
    merlonRow(from + parapet, to + parapet, height);
    glm::vec2 rail = -outward * (thickness * 0.5f - 0.15f);
    mesh_.box(placeOnGround(ground(middle + rail, height), {length, 0.45f, 0.3f}, yaw), palette::stone);
}

void FortressBuilder::flag(const glm::vec3 &base, const Surface &banner) {
    glm::vec3 top = base + glm::vec3(0.0f, 2.8f, 0.0f);
    mesh_.box(between(base, top, 0.09f), palette::iron);
    mesh_.box(place(top, glm::vec3(0.22f)), palette::gold);
    std::size_t cloth = mesh_.vertexCount();
    mesh_.box(place(base + glm::vec3(0.72f, 2.25f, 0.0f), {1.3f, 0.75f, 0.05f}), banner);
    mesh_.setSway(cloth, [&](const glm::vec3 &point) { return (point.x - base.x) / 1.37f; });
}

void FortressBuilder::arrowSlits(glm::vec2 center, float radius, float height) {
    constexpr int perRing = 6;
    for (float level : {0.35f, 0.65f}) {
        for (int i = 0; i < perRing; ++i) {
            float angle = glm::two_pi<float>() * static_cast<float>(i) / perRing + level;
            glm::vec2 point = center + glm::vec2(std::cos(angle), std::sin(angle)) * (radius - 0.02f);
            mesh_.box(place(ground(point, height * level), {0.28f, 1.1f, 0.14f}, yawFacing(angle)),
                      palette::window);
        }
    }
}

void FortressBuilder::roundTower(glm::vec2 center, float radius, float height, const Surface &banner) {
    float plinth = 2.0f * (radius + 0.3f);
    float body = 2.0f * radius;
    float corbel = 2.0f * (radius + 0.35f);
    float eaves = 2.0f * (radius + 0.55f);
    float roofHeight = radius * 2.1f;
    mesh_.cylinder(placeOnGround(ground(center, -0.5f), {plinth, 2.0f, plinth}), roundSegments,
                   palette::darkStone);
    mesh_.cylinder(placeOnGround(ground(center, -0.5f), {body, height + 0.5f, body}), roundSegments,
                   palette::stone);
    mesh_.cylinder(placeOnGround(ground(center, height - 0.7f), {corbel, 0.7f, corbel}), roundSegments,
                   palette::darkStone);
    arrowSlits(center, radius, height);
    mesh_.cone(placeOnGround(ground(center, height), {eaves, roofHeight, eaves}), roundSegments,
               palette::redRoof);
    flag(ground(center, height + roofHeight - 0.2f), banner);
}

void FortressBuilder::curtainWalls() {
    float s = layout_.halfSize;
    float gate = layout_.gatehouseOffset();
    wall({-s, -s}, {s, -s});
    wall({s, -s}, {s, s});
    wall({-s, s}, {-s, -s});
    wall({-s, s}, {-gate, s});
    wall({gate, s}, {s, s});
}

void FortressBuilder::cornerTowers() {
    float s = layout_.halfSize;
    for (glm::vec2 corner : {glm::vec2(-s, -s), glm::vec2(s, -s), glm::vec2(s, s), glm::vec2(-s, s)}) {
        roundTower(corner, layout_.towerRadius, layout_.towerHeight, palette::crimson);
    }
}

void FortressBuilder::gatehouse() {
    float s = layout_.halfSize;
    float height = layout_.gatehouseHeight;
    float gate = layout_.gateWidth;
    float archBottom = 4.6f;
    glm::vec2 footprint{3.4f, 4.2f};
    float front = s + footprint.y * 0.5f;
    for (float sign : {-1.0f, 1.0f}) {
        glm::vec2 center{sign * layout_.gatehouseOffset(), s};
        mesh_.box(placeOnGround(ground(center, -0.5f), {footprint.x, height + 0.5f, footprint.y}),
                  palette::stone);
        mesh_.box(placeOnGround(ground(center, -0.5f), {footprint.x + 0.4f, 1.5f, footprint.y + 0.4f}),
                  palette::darkStone);
        merlonRing(center, footprint, height);
        std::size_t cloth = mesh_.vertexCount();
        mesh_.box(place({center.x, 5.2f, front + 0.08f}, {1.1f, 2.8f, 0.06f}), palette::crimson);
        mesh_.setSway(cloth, [](const glm::vec3 &point) { return (6.6f - point.y) / 2.8f * 0.3f; });
        mesh_.box(place({center.x, 6.7f, front + 0.05f}, {1.2f, 0.18f, 0.08f}), palette::gold);
        mesh_.box(place({center.x, 7.8f, front}, {0.3f, 1.1f, 0.1f}), palette::window);
    }
    mesh_.box(place({0.0f, (archBottom + height) * 0.5f, s}, {gate, height - archBottom, footprint.y}),
              palette::stone);
    merlonRow({-gate * 0.5f, front - 0.25f}, {gate * 0.5f, front - 0.25f}, height);
    merlonRow({-gate * 0.5f, s - footprint.y * 0.5f + 0.25f}, {gate * 0.5f, s - footprint.y * 0.5f + 0.25f},
              height);
    float bars = front - 0.5f;
    for (float x = -gate * 0.5f + 0.3f; x < gate * 0.5f; x += 0.45f) {
        mesh_.box(between({x, 3.0f, bars}, {x, archBottom, bars}, 0.09f), palette::iron);
    }
    for (float y : {3.3f, 4.0f}) {
        mesh_.box(between({-gate * 0.5f, y, bars}, {gate * 0.5f, y, bars}, 0.09f), palette::iron);
    }
    for (float sign : {-1.0f, 1.0f}) {
        mesh_.box(place({sign * (gate * 0.5f - 0.12f), 2.1f, s - 1.0f}, {0.16f, 4.2f, 1.9f}),
                  palette::darkWood);
    }
}

void FortressBuilder::drawbridge() {
    float start = layout_.halfSize + 2.1f;
    float end = start + layout_.bridgeLength;
    float width = layout_.gateWidth - 0.4f;
    mesh_.box(place({0.0f, 0.0f, (start + end) * 0.5f}, {width, 0.3f, layout_.bridgeLength}), palette::wood);
    for (float z = start + 0.3f; z < end; z += 0.6f) {
        mesh_.box(place({0.0f, 0.17f, z}, {width, 0.04f, 0.12f}), palette::darkWood);
    }
    for (float sign : {-1.0f, 1.0f}) {
        glm::vec3 anchor{sign * (width * 0.5f - 0.2f), 0.2f, end - 0.4f};
        glm::vec3 winch{sign * (width * 0.5f + 0.1f), 7.0f, start - 0.05f};
        mesh_.box(between(anchor, winch, 0.07f), palette::iron);
        mesh_.box(placeOnGround({sign * (width * 0.5f + 0.15f), -0.2f, end - 0.2f}, {0.3f, 1.4f, 0.3f}),
                  palette::darkWood);
    }
}

void FortressBuilder::keepWindows(glm::vec2 center, float half) {
    for (glm::vec2 normal : {glm::vec2(0, 1), glm::vec2(1, 0), glm::vec2(0, -1), glm::vec2(-1, 0)}) {
        glm::vec2 tangent{-normal.y, normal.x};
        float yaw = normal.x != 0.0f ? glm::half_pi<float>() : 0.0f;
        for (float column : {-2.6f, 0.0f, 2.6f}) {
            for (float y : {6.5f, 10.5f}) {
                glm::vec2 opening = center + normal * (half + 0.02f) + tangent * column;
                glm::vec2 sill = center + normal * (half + 0.08f) + tangent * column;
                mesh_.box(place(ground(opening, y), {0.75f, 1.4f, 0.1f}, yaw), palette::window);
                mesh_.box(place(ground(sill, y - 0.78f), {1.0f, 0.15f, 0.25f}, yaw), palette::darkStone);
            }
        }
    }
}

void FortressBuilder::keep() {
    glm::vec2 center = layout_.keepCenter;
    float size = layout_.keepSize;
    float height = layout_.keepHeight;
    float half = size * 0.5f;
    mesh_.box(placeOnGround(ground(center, -0.5f), {size + 0.8f, 2.1f, size + 0.8f}), palette::darkStone);
    mesh_.box(placeOnGround(ground(center, -0.5f), {size, height + 0.5f, size}), palette::stone);
    for (float y : {height * 0.45f, height - 0.4f}) {
        mesh_.box(placeOnGround(ground(center, y), {size + 0.4f, 0.4f, size + 0.4f}), palette::darkStone);
    }
    keepWindows(center, half);
    mesh_.box(placeOnGround(ground(center + glm::vec2(0.0f, half + 0.03f), 0.0f), {1.8f, 2.8f, 0.12f}),
              palette::darkWood);
    mesh_.box(placeOnGround(ground(center + glm::vec2(0.0f, half + 0.6f), -0.3f), {3.0f, 0.45f, 1.2f}),
              palette::darkStone);
    float roofHeight = 6.5f;
    mesh_.pyramid(placeOnGround(ground(center, height), {size + 0.6f, roofHeight, size + 0.6f}),
                  palette::slateRoof);
    flag(ground(center, height + roofHeight - 0.2f), palette::royalBlue);
    for (glm::vec2 corner :
         {glm::vec2(-half, -half), glm::vec2(half, -half), glm::vec2(half, half), glm::vec2(-half, half)}) {
        roundTower(center + corner, 1.25f, height + 1.8f, palette::crimson);
    }
}

void FortressBuilder::house(glm::vec2 center, const glm::vec3 &size, float yaw, const Surface &walls,
                            const Surface &roof) {
    mesh_.box(placeOnGround(ground(center, -0.3f), {size.x, size.y + 0.3f, size.z}, yaw), walls);
    mesh_.prism(placeOnGround(ground(center, size.y), {size.x + 0.5f, size.z * 0.55f, size.z + 0.6f}, yaw),
                roof);
    glm::vec2 front = center + facingOf(yaw) * (size.z * 0.5f + 0.03f);
    mesh_.box(placeOnGround(ground(front, 0.0f), {1.1f, 2.0f, 0.1f}, yaw), palette::darkWood);
    for (float sign : {-1.0f, 1.0f}) {
        glm::vec2 opening = front + sideOf(yaw) * (sign * size.x * 0.3f);
        mesh_.box(place(ground(opening, size.y * 0.6f), {0.7f, 0.7f, 0.08f}, yaw), palette::window);
    }
}

void FortressBuilder::well(glm::vec2 center) {
    mesh_.cylinder(placeOnGround(ground(center, -0.2f), {2.0f, 1.1f, 2.0f}), roundSegments, palette::stone);
    mesh_.cylinder(placeOnGround(ground(center, 0.88f), {1.5f, 0.04f, 1.5f}), roundSegments, palette::window);
    for (float sign : {-1.0f, 1.0f}) {
        mesh_.box(placeOnGround(ground(center + glm::vec2(sign * 0.85f, 0.0f), 0.0f), {0.18f, 2.4f, 0.18f}),
                  palette::darkWood);
    }
    mesh_.box(between(ground(center, 1.9f) - glm::vec3(0.9f, 0.0f, 0.0f),
                      ground(center, 1.9f) + glm::vec3(0.9f, 0.0f, 0.0f), 0.12f),
              palette::darkWood);
    mesh_.prism(placeOnGround(ground(center, 2.3f), {2.4f, 0.9f, 1.6f}), palette::thatch);
}

void FortressBuilder::courtyard() {
    float inner = layout_.halfSize - layout_.wallThickness * 0.5f;
    float half = glm::half_pi<float>();
    house({-inner + 2.2f, 3.0f}, {4.8f, 3.2f, 3.6f}, half, palette::plaster, palette::thatch);
    house({-inner + 2.2f, 8.6f}, {4.6f, 3.0f, 3.6f}, half, palette::plaster, palette::redRoof);
    house({inner - 2.5f, 5.5f}, {7.5f, 3.6f, 4.2f}, -half, palette::wood, palette::thatch);
    for (glm::vec3 crate : {glm::vec3(inner - 5.4f, 0.0f, 1.0f), glm::vec3(inner - 5.0f, 0.0f, 0.1f),
                            glm::vec3(inner - 5.2f, 0.8f, 0.6f)}) {
        mesh_.box(placeOnGround(crate, glm::vec3(0.8f), crate.x * 0.7f), palette::wood);
    }
    well({-4.5f, 9.0f});
    float keepFront = layout_.keepCenter.y + layout_.keepSize * 0.5f + 1.2f;
    float pathLength = layout_.halfSize - keepFront;
    mesh_.box(placeOnGround({0.0f, -0.05f, keepFront + pathLength * 0.5f}, {2.6f, 0.08f, pathLength}),
              palette::gravel);
}

}

MeshData buildFortress(const FortressLayout &layout) {
    MeshBuilder mesh;
    FortressBuilder fortress(layout, mesh);
    fortress.curtainWalls();
    fortress.cornerTowers();
    fortress.gatehouse();
    fortress.drawbridge();
    fortress.keep();
    fortress.courtyard();
    return mesh.take();
}

}
