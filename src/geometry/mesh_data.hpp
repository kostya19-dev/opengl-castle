#pragma once

#include <cstdint>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <vector>

namespace castle {

enum class Material : std::uint8_t {
    Stone,
    Plaster,
    Roof,
    Wood,
    Grass,
    Dirt,
    Water,
    Foliage,
    Metal,
    Banner,
    Window
};

struct Surface {
    Material material = Material::Stone;
    glm::vec3 color{1.0f};
};

struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec3 color{1.0f};
    glm::vec2 uv{0.0f};
    float material = 0.0f;
    float sway = 0.0f;
    float occlusion = 1.0f;
    float clearance = 0.0f;
};

struct Bounds {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};

    glm::vec3 center() const {
        return (min + max) * 0.5f;
    }
    glm::vec3 size() const {
        return max - min;
    }
};

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;

    bool empty() const {
        return indices.empty();
    }
    std::size_t triangleCount() const {
        return indices.size() / 3;
    }
    Bounds bounds() const;
    void append(const MeshData &other);
};

}
