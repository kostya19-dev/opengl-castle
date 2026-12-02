#include "geometry/mesh_data.hpp"

#include <glm/common.hpp>
#include <limits>

namespace castle {

Bounds MeshData::bounds() const {
    if (vertices.empty()) {
        return {};
    }
    Bounds result{glm::vec3(std::numeric_limits<float>::max()),
                  glm::vec3(std::numeric_limits<float>::lowest())};
    for (const Vertex &vertex : vertices) {
        result.min = glm::min(result.min, vertex.position);
        result.max = glm::max(result.max, vertex.position);
    }
    return result;
}

void MeshData::append(const MeshData &other) {
    auto offset = static_cast<std::uint32_t>(vertices.size());
    vertices.insert(vertices.end(), other.vertices.begin(), other.vertices.end());
    indices.reserve(indices.size() + other.indices.size());
    for (std::uint32_t index : other.indices) {
        indices.push_back(index + offset);
    }
}

}
