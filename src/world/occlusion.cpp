#include "world/occlusion.hpp"

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/vec2.hpp>

namespace castle {

namespace {

constexpr float surfaceOffset = 0.45f;
constexpr float steepFace = 0.35f;
constexpr float steps[] = {0.045f, 0.09f, 0.16f, 0.25f, 0.38f, 0.56f, 0.78f, 1.0f};

float cross2(glm::vec2 a, glm::vec2 b) {
    return a.x * b.y - a.y * b.x;
}

}

HeightField::HeightField(const TerrainShape &terrain, float cellSize)
    : terrain_(terrain), origin_(-terrain.extent), cellSize_(cellSize),
      cells_(static_cast<int>(std::ceil(2.0f * terrain.extent / cellSize))),
      heights_(static_cast<std::size_t>(cells_ * cells_)) {
    for (int row = 0; row < cells_; ++row) {
        for (int column = 0; column < cells_; ++column) {
            float x = origin_ + (static_cast<float>(column) + 0.5f) * cellSize_;
            float z = origin_ + (static_cast<float>(row) + 0.5f) * cellSize_;
            cell(column, row) = terrain.height(x, z);
        }
    }
}

float &HeightField::cell(int column, int row) {
    return heights_[static_cast<std::size_t>(row * cells_ + column)];
}

float HeightField::at(float x, float z) const {
    int column = std::clamp(static_cast<int>(std::floor((x - origin_) / cellSize_)), 0, cells_ - 1);
    int row = std::clamp(static_cast<int>(std::floor((z - origin_) / cellSize_)), 0, cells_ - 1);
    return heights_[static_cast<std::size_t>(row * cells_ + column)];
}

void HeightField::raiseTriangle(const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c) {
    glm::vec2 pa{a.x, a.z};
    glm::vec2 pb{b.x, b.z};
    glm::vec2 pc{c.x, c.z};
    float area = cross2(pb - pa, pc - pa);
    if (std::abs(area) < 1e-4f) {
        return;
    }
    auto index = [&](float coordinate) {
        return std::clamp(static_cast<int>(std::floor((coordinate - origin_) / cellSize_)), 0, cells_ - 1);
    };
    int left = index(std::min({pa.x, pb.x, pc.x}));
    int right = index(std::max({pa.x, pb.x, pc.x}));
    int front = index(std::min({pa.y, pb.y, pc.y}));
    int back = index(std::max({pa.y, pb.y, pc.y}));
    for (int row = front; row <= back; ++row) {
        for (int column = left; column <= right; ++column) {
            glm::vec2 point{origin_ + (static_cast<float>(column) + 0.5f) * cellSize_,
                            origin_ + (static_cast<float>(row) + 0.5f) * cellSize_};
            float wa = cross2(pb - point, pc - point) / area;
            float wb = cross2(pc - point, pa - point) / area;
            float wc = 1.0f - wa - wb;
            if (wa < 0.0f || wb < 0.0f || wc < 0.0f) {
                continue;
            }
            float height = wa * a.y + wb * b.y + wc * c.y;
            float &stored = cell(column, row);
            stored = std::max(stored, height);
        }
    }
}

void HeightField::rasterize(const MeshData &mesh) {
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        raiseTriangle(mesh.vertices[mesh.indices[i]].position, mesh.vertices[mesh.indices[i + 1]].position,
                      mesh.vertices[mesh.indices[i + 2]].position);
    }
}

float occlusionAt(const HeightField &field, const glm::vec3 &position, const glm::vec3 &normal,
                  const OcclusionSettings &settings) {
    glm::vec2 facing{normal.x, normal.z};
    float lean = glm::length(facing);
    bool steep = lean > steepFace;
    glm::vec3 origin = position + normal * (steep ? surfaceOffset : 0.15f);
    origin.y = std::max(origin.y, field.ground(origin.x, origin.z) + 0.1f);
    float blocked = 0.0f;
    int used = 0;
    for (int d = 0; d < settings.directions; ++d) {
        float angle = glm::two_pi<float>() * static_cast<float>(d) / static_cast<float>(settings.directions);
        glm::vec2 direction{std::cos(angle), std::sin(angle)};
        if (steep && glm::dot(direction, facing / lean) < 0.0f) {
            continue;
        }
        float horizon = 0.0f;
        bool buried = field.at(origin.x, origin.z) > origin.y;
        for (float step : steps) {
            float reach = step * settings.reach;
            float rise = field.at(origin.x + direction.x * reach, origin.z + direction.y * reach) - origin.y;
            buried = buried && rise > 0.0f;
            if (!buried) {
                horizon = std::max(horizon, rise / reach);
            }
        }
        blocked += horizon / std::sqrt(1.0f + horizon * horizon);
        ++used;
    }
    float occlusion = 1.0f - settings.strength * blocked / static_cast<float>(std::max(used, 1));
    return std::clamp(occlusion, 0.0f, 1.0f);
}

void bakeOcclusion(MeshData &mesh, const TerrainShape &terrain, const OcclusionSettings &settings) {
    HeightField field(terrain, settings.cellSize);
    field.rasterize(mesh);
    for (Vertex &vertex : mesh.vertices) {
        vertex.occlusion = occlusionAt(field, vertex.position, vertex.normal, settings);
        vertex.clearance = vertex.position.y - terrain.height(vertex.position.x, vertex.position.z);
    }
}

}
