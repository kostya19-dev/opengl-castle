#pragma once

#include "geometry/mesh_data.hpp"

#include <functional>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>

namespace castle {

glm::mat4 place(const glm::vec3 &center, const glm::vec3 &size, float yaw = 0.0f);
glm::mat4 placeOnGround(const glm::vec3 &base, const glm::vec3 &size, float yaw = 0.0f);
glm::mat4 between(const glm::vec3 &from, const glm::vec3 &to, float width);
glm::vec2 planarUv(const glm::vec3 &position, const glm::vec3 &normal);

inline constexpr float texturePeriod = 2.0f;

class MeshBuilder {
  public:
    void box(const glm::mat4 &transform, const Surface &surface);
    void cylinder(const glm::mat4 &transform, int segments, const Surface &surface);
    void cone(const glm::mat4 &transform, int segments, const Surface &surface);
    void pyramid(const glm::mat4 &transform, const Surface &surface);
    void prism(const glm::mat4 &transform, const Surface &surface);
    void triangle(const Vertex &a, const Vertex &b, const Vertex &c);
    void setSway(std::size_t firstVertex, const std::function<float(const glm::vec3 &)> &weight);

    std::size_t vertexCount() const {
        return data_.vertices.size();
    }

    const MeshData &data() const {
        return data_;
    }
    MeshData take();

  private:
    std::uint32_t push(const glm::vec3 &position, const glm::vec3 &normal, const Surface &surface,
                       const glm::vec2 &uv);
    void flatTriangle(const glm::mat4 &transform, const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c,
                      const Surface &surface);
    void flatQuad(const glm::mat4 &transform, const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c,
                  const glm::vec3 &d, const Surface &surface);

    MeshData data_;
};

}
