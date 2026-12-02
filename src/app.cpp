#include "app.hpp"

#include "gl/render_target.hpp"
#include "render/screenshot.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>

namespace castle {

namespace {

constexpr float orbitSensitivity = 0.005f;
constexpr float autoRotateSpeed = 0.06f;
constexpr float hoursPerSecond = 0.25f;

App &appOf(GLFWwindow *window) {
    return *static_cast<App *>(glfwGetWindowUserPointer(window));
}

bool uniform(const std::vector<std::uint8_t> &pixels) {
    return std::all_of(pixels.begin(), pixels.end(), [&](std::uint8_t value) { return value == pixels[0]; });
}

}

App::App(const Options &options)
    : options_(options), window_(options.width, options.height, "Castle", !options.headless()),
      renderer_(buildWorld(WorldSettings{}), defaultShaderDirectory()) {
    GLFWwindow *handle = window_.handle();
    setHour(options.hour);
    glfwSetWindowUserPointer(handle, this);
    glfwSetCursorPosCallback(handle, [](GLFWwindow *w, double x, double y) { appOf(w).onCursor(x, y); });
    glfwSetMouseButtonCallback(
        handle, [](GLFWwindow *w, int button, int action, int) { appOf(w).onButton(button, action); });
    glfwSetScrollCallback(handle, [](GLFWwindow *w, double, double offset) { appOf(w).onScroll(offset); });
    glfwSetKeyCallback(handle,
                       [](GLFWwindow *w, int key, int, int action, int) { appOf(w).onKey(key, action); });
}

int App::run() {
    if (options_.screenshot) {
        capture(*options_.screenshot, options_.width, options_.height, options_.time);
    } else if (options_.benchmarkFrames) {
        benchmark(*options_.benchmarkFrames);
    } else {
        loop();
    }
    return 0;
}

void App::benchmark(int frames) {
    RenderTarget target(options_.width, options_.height);
    Viewport viewport{options_.width, options_.height, target.framebuffer()};
    constexpr float frameStep = 1.0f / 60.0f;
    auto start = std::chrono::steady_clock::now();
    for (int frame = 0; frame < frames; ++frame) {
        float time = static_cast<float>(frame) * frameStep;
        setHour(options_.hour + time * hoursPerSecond);
        renderer_.render(camera_, viewport, time);
        glFinish();
    }
    std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;
    std::cout << "Кадров: " << frames << ", среднее время кадра: " << elapsed.count() / frames << " мс\n";
}

void App::loop() {
    double previous = glfwGetTime();
    while (window_.open()) {
        double now = glfwGetTime();
        auto delta = static_cast<float>(now - previous);
        previous = now;
        time_ += delta;
        if (dayCycle_) {
            setHour(hour_ + delta * hoursPerSecond);
        }
        if (autoRotate_ && !dragging_) {
            camera_.orbit(delta * autoRotateSpeed, 0.0f);
        }
        glm::ivec2 size = window_.framebufferSize();
        if (size.x > 0 && size.y > 0) {
            renderer_.render(camera_, {size.x, size.y, 0}, time_);
        }
        window_.present();
    }
}

void App::setHour(float hour) {
    hour_ = wrapHour(hour);
    renderer_.setLighting(lightingAt(hour_));
}

void App::capture(const std::filesystem::path &path, int width, int height, float time) const {
    RenderTarget target(width, height);
    renderer_.render(camera_, {width, height, target.framebuffer()}, time);
    std::vector<std::uint8_t> pixels = target.readPixels();
    if (uniform(pixels)) {
        throw std::runtime_error("Кадр получился пустым");
    }
    savePng(path, width, height, pixels);
    std::cout << "Сохранено: " << path.string() << '\n';
}

void App::onCursor(double x, double y) {
    glm::dvec2 position{x, y};
    if (dragging_) {
        glm::dvec2 delta = position - cursor_;
        camera_.orbit(static_cast<float>(-delta.x) * orbitSensitivity,
                      static_cast<float>(delta.y) * orbitSensitivity);
    }
    cursor_ = position;
}

void App::onButton(int button, int action) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        dragging_ = action == GLFW_PRESS;
    }
}

void App::onScroll(double offset) {
    camera_.zoom(static_cast<float>(offset));
}

void App::onKey(int key, int action) {
    if (action != GLFW_PRESS) {
        return;
    }
    switch (key) {
    case GLFW_KEY_ESCAPE:
        window_.close();
        break;
    case GLFW_KEY_SPACE:
        autoRotate_ = !autoRotate_;
        break;
    case GLFW_KEY_T:
        dayCycle_ = !dayCycle_;
        break;
    case GLFW_KEY_LEFT_BRACKET:
        setHour(hour_ - 1.0f);
        break;
    case GLFW_KEY_RIGHT_BRACKET:
        setHour(hour_ + 1.0f);
        break;
    case GLFW_KEY_R:
        camera_.reset();
        break;
    case GLFW_KEY_P: {
        glm::ivec2 size = window_.framebufferSize();
        capture("castle-" + std::to_string(++savedFrames_) + ".png", size.x, size.y, time_);
        break;
    }
    default:
        break;
    }
}

}
