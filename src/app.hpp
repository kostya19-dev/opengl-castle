#pragma once

#include "render/camera.hpp"
#include "render/renderer.hpp"
#include "window.hpp"

#include <filesystem>
#include <glm/vec2.hpp>
#include <optional>

namespace castle {

struct Options {
    std::optional<std::filesystem::path> screenshot;
    std::optional<int> benchmarkFrames;
    int width = 1600;
    int height = 900;
    float time = 0.0f;
    float hour = 15.0f;

    bool headless() const {
        return screenshot || benchmarkFrames;
    }
};

class App {
  public:
    explicit App(const Options &options);

    int run();

  private:
    void loop();
    void benchmark(int frames);
    void capture(const std::filesystem::path &path, int width, int height, float time) const;
    void onCursor(double x, double y);
    void onButton(int button, int action);
    void onScroll(double offset);
    void onKey(int key, int action);
    void setHour(float hour);

    Options options_;
    Window window_;
    Renderer renderer_;
    OrbitCamera camera_;
    glm::dvec2 cursor_{0.0};
    bool dragging_ = false;
    bool autoRotate_ = true;
    bool dayCycle_ = false;
    float hour_ = 15.0f;
    int savedFrames_ = 0;
    float time_ = 0.0f;
};

}
