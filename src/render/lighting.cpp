#include "render/lighting.hpp"

#include <algorithm>
#include <cmath>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/trigonometric.hpp>

namespace castle {

namespace {

struct Atmosphere {
    glm::vec3 light;
    glm::vec3 sky;
    glm::vec3 horizon;
    glm::vec3 ground;
};

const Atmosphere noon{
    {2.6f, 2.29f, 1.82f}, {0.20f, 0.42f, 0.85f}, {0.60f, 0.72f, 0.88f}, {0.16f, 0.15f, 0.12f}};
const Atmosphere dusk{
    {2.1f, 1.05f, 0.48f}, {0.22f, 0.27f, 0.52f}, {0.95f, 0.54f, 0.30f}, {0.12f, 0.09f, 0.08f}};
const Atmosphere midnight{
    {0.16f, 0.21f, 0.36f}, {0.010f, 0.018f, 0.045f}, {0.030f, 0.045f, 0.090f}, {0.012f, 0.012f, 0.018f}};

float smoothstep(float edge0, float edge1, float x) {
    float t = std::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

Atmosphere blend(const Atmosphere &a, const Atmosphere &b, float t) {
    return {glm::mix(a.light, b.light, t), glm::mix(a.sky, b.sky, t), glm::mix(a.horizon, b.horizon, t),
            glm::mix(a.ground, b.ground, t)};
}

}

float wrapHour(float hour) {
    return hour - 24.0f * std::floor(hour / 24.0f);
}

Lighting lightingAt(float hour) {
    float angle = (wrapHour(hour) - 6.0f) / 24.0f * glm::two_pi<float>();
    glm::vec3 sun = glm::normalize(glm::vec3(std::cos(angle), std::sin(angle) * 0.85f, 0.5f));
    glm::vec3 moon = glm::normalize(glm::vec3(-sun.x, -sun.y, sun.z));
    float daylight = smoothstep(-0.08f, 0.3f, sun.y);
    float twilight = smoothstep(-0.25f, -0.02f, sun.y) * (1.0f - smoothstep(0.02f, 0.35f, sun.y));
    Atmosphere atmosphere = blend(blend(midnight, noon, daylight), dusk, twilight * 0.85f);
    float sunStrength = smoothstep(0.0f, 0.25f, sun.y);
    float moonStrength = smoothstep(0.0f, 0.25f, moon.y);

    Lighting lighting;
    lighting.sunDirection = sun;
    lighting.moonDirection = moon;
    lighting.sunColor = atmosphere.light;
    bool sunLeads = sunStrength >= moonStrength;
    lighting.lightDirection = sunLeads ? sun : moon;
    lighting.lightColor = sunLeads ? atmosphere.light * sunStrength : midnight.light * moonStrength;
    lighting.skyColor = atmosphere.sky;
    lighting.horizonColor = atmosphere.horizon;
    lighting.groundColor = atmosphere.ground;
    lighting.night = 1.0f - smoothstep(-0.2f, 0.05f, sun.y);
    lighting.fogDensity = glm::mix(0.0042f, 0.0060f, lighting.night);
    lighting.exposure = glm::mix(1.1f, 2.0f, lighting.night);
    return lighting;
}

bool shadowsStale(const glm::vec3 &baked, const glm::vec3 &current) {
    const float maxDrift = std::cos(glm::radians(0.3f));
    return glm::dot(baked, current) < maxDrift;
}

}
