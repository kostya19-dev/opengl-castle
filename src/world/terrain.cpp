#include "world/terrain.hpp"

#include "world/palette.hpp"

#include <algorithm>
#include <cmath>
#include <glm/common.hpp>
#include <glm/geometric.hpp>

namespace castle {

namespace {

float smoothstep(float edge0, float edge1, float x) {
    float t = std::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float hash(float x, float z) {
    float value = std::sin(x * 127.1f + z * 311.7f) * 43758.5453f;
    return value - std::floor(value);
}

glm::vec3 normalAt(const TerrainShape &shape, float x, float z) {
    constexpr float step = 0.25f;
    float dx = shape.height(x - step, z) - shape.height(x + step, z);
    float dz = shape.height(x, z - step) - shape.height(x, z + step);
    return glm::normalize(glm::vec3(dx, 2.0f * step, dz));
}

Vertex groundVertex(const TerrainShape &shape, float x, float z) {
    Vertex vertex;
    vertex.position = {x, shape.height(x, z), z};
    vertex.uv = {x, z};
    vertex.normal = normalAt(shape, x, z);
    float bank = smoothstep(-0.15f, -0.6f, vertex.position.y);
    float steep = smoothstep(0.92f, 0.75f, vertex.normal.y);
    float dirt = std::max(bank, steep);
    glm::vec3 grass = glm::mix(palette::meadow.color, palette::dryGrass.color,
                               hash(std::floor(x * 0.5f), std::floor(z * 0.5f)) * 0.6f);
    vertex.color = glm::mix(grass, palette::mud.color, dirt);
    vertex.material = static_cast<float>(dirt > 0.5f ? Material::Dirt : Material::Grass);
    if (shape.onRoad(x, z)) {
        vertex.color = palette::gravel.color;
        vertex.material = static_cast<float>(Material::Dirt);
    }
    return vertex;
}

void appendGrid(MeshData &mesh, int columns, int rows, auto &&includeCell) {
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (!includeCell(column, row)) {
                continue;
            }
            auto a = static_cast<std::uint32_t>(row * (columns + 1) + column);
            auto b = a + static_cast<std::uint32_t>(columns + 1);
            auto c = a + 1;
            auto d = b + 1;
            mesh.indices.insert(mesh.indices.end(), {a, b, c, c, b, d});
        }
    }
}

}

float TerrainShape::distanceFromCenter(float x, float z) const {
    return std::pow(std::pow(std::abs(x), 6.0f) + std::pow(std::abs(z), 6.0f), 1.0f / 6.0f);
}

bool TerrainShape::insideMoat(float x, float z) const {
    float distance = distanceFromCenter(x, z);
    return distance > moatInner && distance < moatOuter;
}

bool TerrainShape::onRoad(float x, float z) const {
    return std::abs(x) < roadHalfWidth && z > moatOuter - 0.5f;
}

float TerrainShape::height(float x, float z) const {
    float distance = distanceFromCenter(x, z);
    float moat = smoothstep(moatInner, moatInner + 1.4f, distance) *
                 (1.0f - smoothstep(moatOuter - 1.4f, moatOuter, distance));
    float radius = std::hypot(x, z);
    float meadowWaves = 0.35f * std::sin(x * 0.19f + z * 0.11f) * std::cos(z * 0.17f - x * 0.07f);
    float rolling = smoothstep(moatOuter + 1.0f, moatOuter + 9.0f, distance) * meadowWaves;
    float hills = smoothstep(hillsStart, extent, radius) * hillsHeight *
                  (0.65f + 0.35f * std::sin(x * 0.061f) * std::cos(z * 0.083f));
    if (onRoad(x, z)) {
        rolling *= 0.3f;
    }
    return -moatDepth * moat + rolling + hills;
}

MeshData buildTerrain(const TerrainShape &shape, int resolution) {
    MeshData mesh;
    float cell = 2.0f * shape.extent / static_cast<float>(resolution);
    mesh.vertices.reserve(static_cast<std::size_t>((resolution + 1) * (resolution + 1)));
    for (int row = 0; row <= resolution; ++row) {
        for (int column = 0; column <= resolution; ++column) {
            float x = -shape.extent + static_cast<float>(column) * cell;
            float z = -shape.extent + static_cast<float>(row) * cell;
            mesh.vertices.push_back(groundVertex(shape, x, z));
        }
    }
    appendGrid(mesh, resolution, resolution, [](int, int) { return true; });
    return mesh;
}

MeshData buildWater(const TerrainShape &shape, float cellSize) {
    MeshData mesh;
    float half = shape.moatOuter + 1.0f;
    int cells = static_cast<int>(std::ceil(2.0f * half / cellSize));
    auto coordinate = [&](int index) { return -half + static_cast<float>(index) * cellSize; };
    for (int row = 0; row <= cells; ++row) {
        for (int column = 0; column <= cells; ++column) {
            Vertex vertex;
            vertex.position = {coordinate(column), shape.waterLevel, coordinate(row)};
            vertex.uv = {vertex.position.x, vertex.position.z};
            vertex.color = palette::water.color;
            vertex.material = static_cast<float>(Material::Water);
            mesh.vertices.push_back(vertex);
        }
    }
    appendGrid(mesh, cells, cells, [&](int column, int row) {
        float x = coordinate(column) + cellSize * 0.5f;
        float z = coordinate(row) + cellSize * 0.5f;
        float distance = shape.distanceFromCenter(x, z);
        return distance > shape.moatInner - cellSize && distance < shape.moatOuter + cellSize;
    });
    return mesh;
}

}
