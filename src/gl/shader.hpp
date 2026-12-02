#pragma once

#include <GL/glew.h>
#include <filesystem>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

namespace castle {

class Shader {
  public:
    Shader(const std::filesystem::path &vertex, const std::filesystem::path &fragment);
    ~Shader();
    Shader(const Shader &) = delete;
    Shader &operator=(const Shader &) = delete;

    void use() const;
    void set(const char *name, int value) const;
    void set(const char *name, float value) const;
    void set(const char *name, const glm::vec3 &value) const;
    void set(const char *name, const glm::mat4 &value) const;

  private:
    GLuint program_ = 0;
};

}
