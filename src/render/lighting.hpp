#pragma once

#include <glm/vec3.hpp>

namespace castle {

struct Lighting {
    glm::vec3 sunDirection{0.0f, 1.0f, 0.0f};
    glm::vec3 moonDirection{0.0f, -1.0f, 0.0f};
    glm::vec3 sunColor{1.0f};
    glm::vec3 lightDirection{0.0f, 1.0f, 0.0f};
    glm::vec3 lightColor{1.0f};
    glm::vec3 skyColor{0.3f, 0.5f, 0.9f};
    glm::vec3 horizonColor{0.8f};
    glm::vec3 groundColor{0.2f};
    float fogDensity = 0.004f;
    float exposure = 1.1f;
    float night = 0.0f;
};

float wrapHour(float hour);
Lighting lightingAt(float hour);
bool shadowsStale(const glm::vec3 &baked, const glm::vec3 &current);

}
