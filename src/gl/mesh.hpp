#pragma once

#include "geometry/mesh_data.hpp"

#include <GL/glew.h>

namespace castle {

class Mesh {
  public:
    explicit Mesh(const MeshData &data);
    ~Mesh();
    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;

    void draw() const;

  private:
    GLuint vertexArray_ = 0;
    GLuint vertexBuffer_ = 0;
    GLuint indexBuffer_ = 0;
    GLsizei indexCount_ = 0;
};

}
