#pragma once

#include "gl/mesh.hpp"
#include "gl/shader.hpp"
#include "gl/shadow_map.hpp"
#include "render/camera.hpp"
#include "world/world.hpp"

#include <filesystem>

namespace castle {

struct Lighting {
    glm::vec3 sunDirection{0.0f, 1.0f, 0.0f};
    glm::vec3 sunColor{1.0f};
    glm::vec3 skyColor{0.3f, 0.5f, 0.9f};
    glm::vec3 horizonColor{0.8f, 0.8f, 0.8f};
    glm::vec3 groundColor{0.2f, 0.2f, 0.2f};
    float fogDensity = 0.006f;
    float exposure = 1.1f;
};

Lighting afternoonLighting();
std::filesystem::path defaultShaderDirectory();

struct Viewport {
    int width = 1;
    int height = 1;
    GLuint framebuffer = 0;
};

class Renderer {
  public:
    Renderer(const World &world, const std::filesystem::path &shaderDirectory);
    ~Renderer();
    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;

    void render(const OrbitCamera &camera, const Viewport &viewport, float time) const;

  private:
    void bakeShadows();
    void drawSky(const glm::mat4 &viewProjection, const glm::vec3 &eye, float time) const;
    void drawScene(const glm::mat4 &viewProjection, const glm::vec3 &eye, float time) const;

    Lighting lighting_;
    Shader sceneShader_;
    Shader shadowShader_;
    Shader skyShader_;
    Mesh solid_;
    Mesh water_;
    ShadowMap shadowMap_;
    glm::mat4 lightSpace_{1.0f};
    Bounds bounds_;
    GLuint emptyVertexArray_ = 0;
};

}
