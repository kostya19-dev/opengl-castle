#include "window.hpp"

#include <iostream>
#include <stdexcept>

namespace castle {

Window::Window(int width, int height, const char *title, bool visible) {
    glfwSetErrorCallback(
        [](int code, const char *text) { std::cerr << "GLFW " << code << ": " << text << '\n'; });
    if (!glfwInit()) {
        throw std::runtime_error("Не удалось инициализировать GLFW");
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_VISIBLE, visible ? GLFW_TRUE : GLFW_FALSE);
    handle_ = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (!handle_) {
        glfwTerminate();
        throw std::runtime_error("Не удалось создать окно OpenGL 3.3");
    }
    glfwMakeContextCurrent(handle_);
    glfwSwapInterval(1);
    glewExperimental = GL_TRUE;
    GLenum status = glewInit();
    while (glGetError() != GL_NO_ERROR) {
    }
    if (status != GLEW_OK) {
        glfwDestroyWindow(handle_);
        glfwTerminate();
        throw std::runtime_error("Не удалось загрузить функции OpenGL");
    }
    glEnable(GL_MULTISAMPLE);
}

Window::~Window() {
    glfwDestroyWindow(handle_);
    glfwTerminate();
}

bool Window::open() const {
    return !glfwWindowShouldClose(handle_);
}

void Window::close() const {
    glfwSetWindowShouldClose(handle_, GLFW_TRUE);
}

void Window::present() const {
    glfwSwapBuffers(handle_);
    glfwPollEvents();
}

glm::ivec2 Window::framebufferSize() const {
    glm::ivec2 size;
    glfwGetFramebufferSize(handle_, &size.x, &size.y);
    return size;
}

}
