#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

namespace castle {

class OrbitCamera {
  public:
    glm::vec3 position() const;
    glm::mat4 view() const;
    glm::mat4 projection(float aspect) const;

    void orbit(float deltaYaw, float deltaPitch);
    void zoom(float steps);
    void reset();

    float yaw() const {
        return yaw_;
    }
    float pitch() const {
        return pitch_;
    }
    float distance() const {
        return distance_;
    }

  private:
    glm::vec3 target_{0.0f, 4.0f, -1.0f};
    float yaw_ = 0.62f;
    float pitch_ = 0.36f;
    float distance_ = 64.0f;
};

}
