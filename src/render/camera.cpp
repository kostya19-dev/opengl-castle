#include "render/camera.hpp"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace castle {

namespace {

constexpr float minPitch = 0.05f;
constexpr float maxPitch = 1.35f;
constexpr float minDistance = 14.0f;
constexpr float maxDistance = 150.0f;
constexpr float fieldOfView = 0.85f;

}

glm::vec3 OrbitCamera::position() const {
    glm::vec3 offset{std::cos(pitch_) * std::sin(yaw_), std::sin(pitch_), std::cos(pitch_) * std::cos(yaw_)};
    return target_ + offset * distance_;
}

glm::mat4 OrbitCamera::view() const {
    return glm::lookAt(position(), target_, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 OrbitCamera::projection(float aspect) const {
    return glm::perspective(fieldOfView, aspect, 0.3f, 600.0f);
}

void OrbitCamera::orbit(float deltaYaw, float deltaPitch) {
    yaw_ += deltaYaw;
    pitch_ = std::clamp(pitch_ + deltaPitch, minPitch, maxPitch);
}

void OrbitCamera::zoom(float steps) {
    distance_ = std::clamp(distance_ * std::pow(0.9f, steps), minDistance, maxDistance);
}

void OrbitCamera::reset() {
    *this = OrbitCamera{};
}

}
