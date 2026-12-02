#include "geometry/mesh_builder.hpp"

#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <utility>

namespace castle {

namespace {

constexpr float H = 0.5f;

glm::vec3 transformPoint(const glm::mat4 &transform, const glm::vec3 &point) {
    return glm::vec3(transform * glm::vec4(point, 1.0f));
}

glm::mat3 normalMatrixOf(const glm::mat4 &transform) {
    return glm::transpose(glm::inverse(glm::mat3(transform)));
}

glm::vec3 ringDirection(float step, int segments) {
    float angle = glm::two_pi<float>() * step / static_cast<float>(segments);
    return {std::cos(angle), 0.0f, std::sin(angle)};
}

glm::vec3 ringPoint(int step, int segments, float y) {
    glm::vec3 direction = ringDirection(static_cast<float>(step), segments) * H;
    return {direction.x, y, direction.z};
}

float wrappedCircumference(const glm::mat4 &transform) {
    float radius = H * 0.5f * (glm::length(glm::vec3(transform[0])) + glm::length(glm::vec3(transform[2])));
    float circumference = glm::two_pi<float>() * radius;
    return std::max(texturePeriod, std::round(circumference / texturePeriod) * texturePeriod);
}

}

glm::vec2 planarUv(const glm::vec3 &position, const glm::vec3 &normal) {
    if (std::abs(normal.y) > 0.95f) {
        return {position.x, position.z};
    }
    glm::vec3 across = glm::normalize(glm::vec3(-normal.z, 0.0f, normal.x));
    glm::vec3 upward = glm::cross(normal, across);
    if (upward.y < 0.0f) {
        upward = -upward;
    }
    return {glm::dot(position, across), glm::dot(position, glm::normalize(upward))};
}

glm::mat4 place(const glm::vec3 &center, const glm::vec3 &size, float yaw) {
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), center);
    transform = glm::rotate(transform, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    return glm::scale(transform, size);
}

glm::mat4 placeOnGround(const glm::vec3 &base, const glm::vec3 &size, float yaw) {
    return place(base + glm::vec3(0.0f, size.y * 0.5f, 0.0f), size, yaw);
}

glm::mat4 between(const glm::vec3 &from, const glm::vec3 &to, float width) {
    glm::vec3 axis = to - from;
    float length = glm::length(axis);
    glm::vec3 along = axis / length;
    glm::vec3 reference =
        std::abs(along.y) > 0.99f ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 side = glm::normalize(glm::cross(reference, along));
    glm::vec3 depth = glm::cross(side, along);
    glm::mat4 transform(1.0f);
    transform[0] = glm::vec4(side * width, 0.0f);
    transform[1] = glm::vec4(along * length, 0.0f);
    transform[2] = glm::vec4(depth * width, 0.0f);
    transform[3] = glm::vec4((from + to) * 0.5f, 1.0f);
    return transform;
}

void MeshBuilder::setSway(std::size_t firstVertex, const std::function<float(const glm::vec3 &)> &weight) {
    for (std::size_t i = firstVertex; i < data_.vertices.size(); ++i) {
        data_.vertices[i].sway = std::clamp(weight(data_.vertices[i].position), 0.0f, 1.0f);
    }
}

MeshData MeshBuilder::take() {
    return std::exchange(data_, MeshData{});
}

std::uint32_t MeshBuilder::push(const glm::vec3 &position, const glm::vec3 &normal, const Surface &surface,
                                const glm::vec2 &uv) {
    Vertex vertex;
    vertex.position = position;
    vertex.normal = glm::normalize(normal);
    vertex.uv = uv;
    vertex.color = surface.color;
    vertex.material = static_cast<float>(surface.material);
    data_.vertices.push_back(vertex);
    return static_cast<std::uint32_t>(data_.vertices.size() - 1);
}

void MeshBuilder::triangle(const Vertex &a, const Vertex &b, const Vertex &c) {
    auto first = static_cast<std::uint32_t>(data_.vertices.size());
    data_.vertices.insert(data_.vertices.end(), {a, b, c});
    data_.indices.insert(data_.indices.end(), {first, first + 1, first + 2});
}

void MeshBuilder::flatTriangle(const glm::mat4 &transform, const glm::vec3 &a, const glm::vec3 &b,
                               const glm::vec3 &c, const Surface &surface) {
    glm::vec3 pa = transformPoint(transform, a);
    glm::vec3 pb = transformPoint(transform, b);
    glm::vec3 pc = transformPoint(transform, c);
    glm::vec3 normal = glm::normalize(glm::cross(pb - pa, pc - pa));
    auto ia = push(pa, normal, surface, planarUv(pa, normal));
    auto ib = push(pb, normal, surface, planarUv(pb, normal));
    auto ic = push(pc, normal, surface, planarUv(pc, normal));
    data_.indices.insert(data_.indices.end(), {ia, ib, ic});
}

void MeshBuilder::flatQuad(const glm::mat4 &transform, const glm::vec3 &a, const glm::vec3 &b,
                           const glm::vec3 &c, const glm::vec3 &d, const Surface &surface) {
    glm::vec3 pa = transformPoint(transform, a);
    glm::vec3 pb = transformPoint(transform, b);
    glm::vec3 pc = transformPoint(transform, c);
    glm::vec3 pd = transformPoint(transform, d);
    glm::vec3 normal = glm::normalize(glm::cross(pb - pa, pc - pa));
    auto ia = push(pa, normal, surface, planarUv(pa, normal));
    auto ib = push(pb, normal, surface, planarUv(pb, normal));
    auto ic = push(pc, normal, surface, planarUv(pc, normal));
    auto id = push(pd, normal, surface, planarUv(pd, normal));
    data_.indices.insert(data_.indices.end(), {ia, ib, ic, ia, ic, id});
}

void MeshBuilder::box(const glm::mat4 &transform, const Surface &surface) {
    flatQuad(transform, {H, -H, H}, {H, -H, -H}, {H, H, -H}, {H, H, H}, surface);
    flatQuad(transform, {-H, -H, -H}, {-H, -H, H}, {-H, H, H}, {-H, H, -H}, surface);
    flatQuad(transform, {-H, H, H}, {H, H, H}, {H, H, -H}, {-H, H, -H}, surface);
    flatQuad(transform, {-H, -H, -H}, {H, -H, -H}, {H, -H, H}, {-H, -H, H}, surface);
    flatQuad(transform, {-H, -H, H}, {H, -H, H}, {H, H, H}, {-H, H, H}, surface);
    flatQuad(transform, {H, -H, -H}, {-H, -H, -H}, {-H, H, -H}, {H, H, -H}, surface);
}

void MeshBuilder::cylinder(const glm::mat4 &transform, int segments, const Surface &surface) {
    glm::mat3 normals = normalMatrixOf(transform);
    glm::vec3 up = glm::normalize(normals * glm::vec3(0.0f, 1.0f, 0.0f));
    float arc = wrappedCircumference(transform) / static_cast<float>(segments);
    auto point = [&](int step, float y) { return transformPoint(transform, ringPoint(step, segments, y)); };
    auto side = [&](int step) { return normals * ringDirection(static_cast<float>(step), segments); };
    auto wall = [&](int step, float y) {
        glm::vec3 position = point(step, y);
        return push(position, side(step), surface, {arc * static_cast<float>(step), position.y});
    };
    auto cap = [&](const glm::vec3 &position, const glm::vec3 &normal) {
        return push(position, normal, surface, planarUv(position, glm::normalize(normal)));
    };
    auto top = cap(transformPoint(transform, {0.0f, H, 0.0f}), up);
    auto bottom = cap(transformPoint(transform, {0.0f, -H, 0.0f}), -up);
    for (int i = 0; i < segments; ++i) {
        int next = i + 1;
        auto b0 = wall(i, -H);
        auto b1 = wall(next, -H);
        auto t0 = wall(i, H);
        auto t1 = wall(next, H);
        data_.indices.insert(data_.indices.end(), {b1, b0, t0, b1, t0, t1});
        auto c0 = cap(point(i, H), up);
        auto c1 = cap(point(next, H), up);
        data_.indices.insert(data_.indices.end(), {top, c1, c0});
        auto d0 = cap(point(i, -H), -up);
        auto d1 = cap(point(next, -H), -up);
        data_.indices.insert(data_.indices.end(), {bottom, d0, d1});
    }
}

void MeshBuilder::cone(const glm::mat4 &transform, int segments, const Surface &surface) {
    glm::mat3 normals = normalMatrixOf(transform);
    glm::vec3 down = glm::normalize(normals * glm::vec3(0.0f, -1.0f, 0.0f));
    float arc = wrappedCircumference(transform) / static_cast<float>(segments);
    auto point = [&](int step) { return transformPoint(transform, ringPoint(step, segments, -H)); };
    auto slope = [&](float step) {
        glm::vec3 direction = ringDirection(step, segments);
        return normals * glm::vec3(direction.x, H, direction.z);
    };
    glm::vec3 apex = transformPoint(transform, {0.0f, H, 0.0f});
    float slant = glm::length(apex - point(0));
    auto cap = [&](const glm::vec3 &position) {
        return push(position, down, surface, planarUv(position, down));
    };
    auto bottom = cap(transformPoint(transform, {0.0f, -H, 0.0f}));
    for (int i = 0; i < segments; ++i) {
        int next = i + 1;
        float middle = static_cast<float>(i) + 0.5f;
        auto b0 = push(point(i), slope(static_cast<float>(i)), surface, {arc * static_cast<float>(i), 0.0f});
        auto b1 = push(point(next), slope(static_cast<float>(next)), surface,
                       {arc * static_cast<float>(next), 0.0f});
        auto tip = push(apex, slope(middle), surface, {arc * middle, slant});
        data_.indices.insert(data_.indices.end(), {b1, b0, tip});
        auto d0 = cap(point(i));
        auto d1 = cap(point(next));
        data_.indices.insert(data_.indices.end(), {bottom, d0, d1});
    }
}

void MeshBuilder::pyramid(const glm::mat4 &transform, const Surface &surface) {
    glm::vec3 apex(0.0f, H, 0.0f);
    flatTriangle(transform, {-H, -H, H}, {H, -H, H}, apex, surface);
    flatTriangle(transform, {H, -H, H}, {H, -H, -H}, apex, surface);
    flatTriangle(transform, {H, -H, -H}, {-H, -H, -H}, apex, surface);
    flatTriangle(transform, {-H, -H, -H}, {-H, -H, H}, apex, surface);
    flatQuad(transform, {-H, -H, -H}, {H, -H, -H}, {H, -H, H}, {-H, -H, H}, surface);
}

void MeshBuilder::prism(const glm::mat4 &transform, const Surface &surface) {
    flatQuad(transform, {-H, -H, H}, {H, -H, H}, {H, H, 0.0f}, {-H, H, 0.0f}, surface);
    flatQuad(transform, {H, -H, -H}, {-H, -H, -H}, {-H, H, 0.0f}, {H, H, 0.0f}, surface);
    flatQuad(transform, {-H, -H, -H}, {H, -H, -H}, {H, -H, H}, {-H, -H, H}, surface);
    flatTriangle(transform, {H, -H, H}, {H, -H, -H}, {H, H, 0.0f}, surface);
    flatTriangle(transform, {-H, -H, -H}, {-H, -H, H}, {-H, H, 0.0f}, surface);
}

}
