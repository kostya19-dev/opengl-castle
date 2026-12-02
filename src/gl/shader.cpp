#include "gl/shader.hpp"

#include <algorithm>
#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <sstream>
#include <stdexcept>
#include <string>

namespace castle {

namespace {

std::string readFile(const std::filesystem::path &path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Не удалось открыть шейдер " + path.string());
    }
    std::ostringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

std::string infoLog(GLuint object, bool program) {
    GLint length = 0;
    program ? glGetProgramiv(object, GL_INFO_LOG_LENGTH, &length)
            : glGetShaderiv(object, GL_INFO_LOG_LENGTH, &length);
    std::string log(static_cast<std::size_t>(std::max(length, 1)), '\0');
    program ? glGetProgramInfoLog(object, length, nullptr, log.data())
            : glGetShaderInfoLog(object, length, nullptr, log.data());
    return log;
}

GLuint compile(GLenum stage, const std::filesystem::path &path) {
    std::string source = readFile(path);
    const char *text = source.c_str();
    GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        std::string log = infoLog(shader, false);
        glDeleteShader(shader);
        throw std::runtime_error("Ошибка компиляции " + path.filename().string() + ":\n" + log);
    }
    return shader;
}

}

Shader::Shader(const std::filesystem::path &vertex, const std::filesystem::path &fragment) {
    GLuint vertexShader = compile(GL_VERTEX_SHADER, vertex);
    GLuint fragmentShader = compile(GL_FRAGMENT_SHADER, fragment);
    program_ = glCreateProgram();
    glAttachShader(program_, vertexShader);
    glAttachShader(program_, fragmentShader);
    glLinkProgram(program_);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    GLint ok = GL_FALSE;
    glGetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok) {
        std::string log = infoLog(program_, true);
        glDeleteProgram(program_);
        throw std::runtime_error("Ошибка компоновки шейдеров:\n" + log);
    }
}

Shader::~Shader() {
    glDeleteProgram(program_);
}

void Shader::use() const {
    glUseProgram(program_);
}

void Shader::set(const char *name, int value) const {
    glUniform1i(glGetUniformLocation(program_, name), value);
}

void Shader::set(const char *name, float value) const {
    glUniform1f(glGetUniformLocation(program_, name), value);
}

void Shader::set(const char *name, const glm::vec3 &value) const {
    glUniform3fv(glGetUniformLocation(program_, name), 1, glm::value_ptr(value));
}

void Shader::set(const char *name, const glm::mat4 &value) const {
    glUniformMatrix4fv(glGetUniformLocation(program_, name), 1, GL_FALSE, glm::value_ptr(value));
}

}
