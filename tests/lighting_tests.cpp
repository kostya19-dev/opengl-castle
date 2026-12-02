#include "check.hpp"
#include "render/lighting.hpp"

#include <cmath>
#include <glm/geometric.hpp>

using namespace castle;

namespace {

float largestStep(float hours, float step, auto &&measure) {
    float largest = 0.0f;
    Lighting previous = lightingAt(0.0f);
    for (float hour = step; hour <= hours; hour += step) {
        Lighting current = lightingAt(hour);
        largest = std::max(largest, measure(previous, current));
        previous = current;
    }
    return largest;
}

}

int main() {
    return check::run({
        {"sun is high at noon and below the horizon at midnight",
         [] {
             check::that(lightingAt(12.0f).sunDirection.y > 0.8f, "noon sun is too low");
             check::that(lightingAt(0.0f).sunDirection.y < -0.8f, "midnight sun is above the horizon");
         }},
        {"night factor follows the sun",
         [] {
             check::that(lightingAt(12.0f).night < 0.01f, "noon looks like night");
             check::that(lightingAt(0.0f).night > 0.99f, "midnight looks like day");
         }},
        {"moon lights the scene at night",
         [] {
             Lighting midnight = lightingAt(0.0f);
             check::that(midnight.lightDirection == midnight.moonDirection, "shadows do not follow the moon");
             check::that(midnight.lightDirection.y > 0.0f, "moon is below the horizon");
         }},
        {"directions are unit vectors",
         [] {
             for (float hour = 0.0f; hour < 24.0f; hour += 0.5f) {
                 Lighting lighting = lightingAt(hour);
                 check::that(std::abs(glm::length(lighting.lightDirection) - 1.0f) < 1e-4f, "light not unit");
                 check::that(std::abs(glm::length(lighting.sunDirection) - 1.0f) < 1e-4f, "sun not unit");
             }
         }},
        {"hours wrap around the day",
         [] {
             check::that(std::abs(wrapHour(25.5f) - 1.5f) < 1e-4f, "positive wrap");
             check::that(std::abs(wrapHour(-1.0f) - 23.0f) < 1e-4f, "negative wrap");
             check::that(lightingAt(30.0f).sunDirection == lightingAt(6.0f).sunDirection,
                         "day is not periodic");
         }},
        {"light changes smoothly when sun and moon swap",
         [] {
             float lightJump = largestStep(24.0f, 0.01f, [](const Lighting &a, const Lighting &b) {
                 return glm::length(a.lightColor - b.lightColor);
             });
             float skyJump = largestStep(24.0f, 0.01f, [](const Lighting &a, const Lighting &b) {
                 return glm::length(a.horizonColor - b.horizonColor);
             });
             check::that(lightJump < 0.05f, "light color jumps by " + std::to_string(lightJump));
             check::that(skyJump < 0.02f, "horizon color jumps by " + std::to_string(skyJump));
         }},
    });
}
