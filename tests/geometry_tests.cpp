#include "check.hpp"
#include "geometry/mesh_builder.hpp"

#include <cmath>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>

using namespace castle;

namespace {

const Surface surface{Material::Stone, {0.5f, 0.5f, 0.5f}};

bool near(float a, float b, float epsilon = 1e-4f) {
    return std::abs(a - b) < epsilon;
}

bool near(const glm::vec3 &a, const glm::vec3 &b, float epsilon = 1e-4f) {
    return glm::length(a - b) < epsilon;
}

void requireConsistentWinding(const MeshData &mesh) {
    for (std::size_t i = 0; i < mesh.indices.size(); i += 3) {
        const Vertex &a = mesh.vertices[mesh.indices[i]];
        const Vertex &b = mesh.vertices[mesh.indices[i + 1]];
        const Vertex &c = mesh.vertices[mesh.indices[i + 2]];
        glm::vec3 geometric = glm::cross(b.position - a.position, c.position - a.position);
        for (const Vertex *vertex : {&a, &b, &c}) {
            check::that(glm::dot(geometric, vertex->normal) > 0.0f, "normal disagrees with winding");
            check::that(near(glm::length(vertex->normal), 1.0f), "normal is not unit length");
        }
    }
}

void requireOutward(const MeshData &mesh, const glm::vec3 &center) {
    for (std::size_t i = 0; i < mesh.indices.size(); i += 3) {
        glm::vec3 centroid =
            (mesh.vertices[mesh.indices[i]].position + mesh.vertices[mesh.indices[i + 1]].position +
             mesh.vertices[mesh.indices[i + 2]].position) /
            3.0f;
        check::that(glm::dot(mesh.vertices[mesh.indices[i]].normal, centroid - center) > 0.0f,
                    "face points inward");
    }
}

MeshData single(const std::function<void(MeshBuilder &)> &build) {
    MeshBuilder builder;
    build(builder);
    return builder.take();
}

}

int main() {
    glm::vec3 center{3.0f, 2.0f, -1.0f};
    glm::mat4 transform = place(center, {2.0f, 4.0f, 1.0f}, 0.7f);
    return check::run({
        {"box has six closed faces",
         [&] {
             MeshData box = single([&](MeshBuilder &b) { b.box(transform, surface); });
             check::that(box.vertices.size() == 24 && box.indices.size() == 36, "unexpected box topology");
             requireConsistentWinding(box);
             requireOutward(box, center);
         }},
        {"round primitives face outward",
         [&] {
             for (auto build : std::initializer_list<std::function<void(MeshBuilder &)>>{
                      [&](MeshBuilder &b) { b.cylinder(transform, 16, surface); },
                      [&](MeshBuilder &b) { b.cone(transform, 16, surface); },
                      [&](MeshBuilder &b) { b.pyramid(transform, surface); },
                      [&](MeshBuilder &b) { b.prism(transform, surface); },
                  }) {
                 MeshData mesh = single(build);
                 requireConsistentWinding(mesh);
                 requireOutward(mesh, center);
             }
         }},
        {"place on ground keeps base at given height",
         [] {
             MeshData box =
                 single([](MeshBuilder &b) { b.box(placeOnGround({1, 5, 2}, {2, 3, 2}), surface); });
             Bounds bounds = box.bounds();
             check::that(near(bounds.min.y, 5.0f) && near(bounds.max.y, 8.0f), "wrong vertical extent");
         }},
        {"yaw turns local x along the requested direction",
         [] {
             glm::mat4 turned = place({0, 0, 0}, {1, 1, 1}, glm::half_pi<float>());
             glm::vec3 axis = glm::vec3(turned * glm::vec4(1, 0, 0, 0));
             check::that(near(axis, {0, 0, -1}), "local x is not rotated to -z");
         }},
        {"beam spans exactly between two points",
         [] {
             glm::vec3 from{1, 2, 3};
             glm::vec3 to{4, 8, -2};
             glm::mat4 beam = between(from, to, 0.2f);
             check::that(near(glm::vec3(beam * glm::vec4(0, -0.5f, 0, 1)), from), "beam start misplaced");
             check::that(near(glm::vec3(beam * glm::vec4(0, 0.5f, 0, 1)), to), "beam end misplaced");
             MeshData mesh = single([&](MeshBuilder &b) { b.box(beam, surface); });
             requireConsistentWinding(mesh);
             requireOutward(mesh, (from + to) * 0.5f);
         }},
        {"append offsets indices",
         [] {
             MeshData first = single([](MeshBuilder &b) { b.box(glm::mat4(1.0f), surface); });
             MeshData second = first;
             first.append(second);
             check::that(first.vertices.size() == 48 && first.indices.size() == 72, "wrong merged size");
             check::that(first.indices[36] == 24, "second mesh indices were not shifted");
         }},
    });
}
