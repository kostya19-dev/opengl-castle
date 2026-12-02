#include "render/renderer.hpp"

#include <glm/gtc/matrix_transform.hpp>

namespace castle {

namespace {

constexpr int shadowResolution = 4096;
constexpr float shadowRadius = 72.0f;
constexpr int shadowUnit = 0;

}

std::filesystem::path defaultShaderDirectory() {
    return CASTLE_SHADER_DIR;
}

Renderer::Renderer(const World &world, const std::filesystem::path &shaderDirectory)
    : lighting_(lightingAt(15.0f)),
      sceneShader_(shaderDirectory / "scene.vert", shaderDirectory / "scene.frag"),
      shadowShader_(shaderDirectory / "shadow.vert", shaderDirectory / "shadow.frag"),
      skyShader_(shaderDirectory / "sky.vert", shaderDirectory / "sky.frag"), solid_(world.solid),
      water_(world.water), shadowMap_(shadowResolution), bounds_(world.bounds) {
    glGenVertexArrays(1, &emptyVertexArray_);
    bakeShadows();
}

Renderer::~Renderer() {
    glDeleteVertexArrays(1, &emptyVertexArray_);
}

void Renderer::bakeShadows() {
    glm::vec3 center = bounds_.center();
    center.y = 0.0f;
    shadowDirection_ = lighting_.lightDirection;
    glm::vec3 eye = center + shadowDirection_ * shadowRadius * 2.0f;
    glm::mat4 view = glm::lookAt(eye, center, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 projection =
        glm::ortho(-shadowRadius, shadowRadius, -shadowRadius, shadowRadius, 1.0f, shadowRadius * 4.0f);
    lightSpace_ = projection * view;
    shadowMap_.bindForWriting();
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 4.0f);
    shadowShader_.use();
    shadowShader_.set("uLightSpace", lightSpace_);
    solid_.draw();
    glDisable(GL_POLYGON_OFFSET_FILL);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::setLighting(const Lighting &lighting) {
    lighting_ = lighting;
    if (glm::length(lighting_.lightDirection - shadowDirection_) > 1e-4f) {
        bakeShadows();
    }
}

void Renderer::render(const OrbitCamera &camera, const Viewport &viewport, float time) const {
    glBindFramebuffer(GL_FRAMEBUFFER, viewport.framebuffer);
    glViewport(0, 0, viewport.width, viewport.height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    float aspect = static_cast<float>(viewport.width) / static_cast<float>(viewport.height);
    glm::mat4 viewProjection = camera.projection(aspect) * camera.view();
    glm::vec3 eye = camera.position();
    drawSky(viewProjection, eye, time);
    drawScene(viewProjection, eye, time);
}

void Renderer::drawSky(const glm::mat4 &viewProjection, const glm::vec3 &eye, float time) const {
    glDisable(GL_DEPTH_TEST);
    skyShader_.use();
    skyShader_.set("uInverseViewProjection", glm::inverse(viewProjection));
    skyShader_.set("uCameraPosition", eye);
    skyShader_.set("uSunDirection", lighting_.sunDirection);
    skyShader_.set("uSunColor", lighting_.sunColor);
    skyShader_.set("uMoonDirection", lighting_.moonDirection);
    skyShader_.set("uNight", lighting_.night);
    skyShader_.set("uSkyColor", lighting_.skyColor);
    skyShader_.set("uHorizonColor", lighting_.horizonColor);
    skyShader_.set("uExposure", lighting_.exposure);
    skyShader_.set("uTime", time);
    glBindVertexArray(emptyVertexArray_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

void Renderer::drawScene(const glm::mat4 &viewProjection, const glm::vec3 &eye, float time) const {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    sceneShader_.use();
    sceneShader_.set("uViewProjection", viewProjection);
    sceneShader_.set("uLightSpace", lightSpace_);
    sceneShader_.set("uCameraPosition", eye);
    sceneShader_.set("uLightDirection", lighting_.lightDirection);
    sceneShader_.set("uLightColor", lighting_.lightColor);
    sceneShader_.set("uNight", lighting_.night);
    sceneShader_.set("uSkyColor", lighting_.skyColor);
    sceneShader_.set("uHorizonColor", lighting_.horizonColor);
    sceneShader_.set("uGroundColor", lighting_.groundColor);
    sceneShader_.set("uFogDensity", lighting_.fogDensity);
    sceneShader_.set("uExposure", lighting_.exposure);
    sceneShader_.set("uTime", time);
    sceneShader_.set("uShadowMap", shadowUnit);
    shadowMap_.bindTexture(shadowUnit);
    solid_.draw();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    water_.draw();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

}
