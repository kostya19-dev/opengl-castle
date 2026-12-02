#pragma once

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/vec2.hpp>

namespace castle {

class Window {
  public:
    Window(int width, int height, const char *title, bool visible);
    ~Window();
    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;

    GLFWwindow *handle() const {
        return handle_;
    }
    bool open() const;
    void close() const;
    void present() const;
    glm::ivec2 framebufferSize() const;

  private:
    GLFWwindow *handle_ = nullptr;
};

}
