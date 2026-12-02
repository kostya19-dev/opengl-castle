#include "gl/render_target.hpp"

#include <algorithm>
#include <stdexcept>

namespace castle {

namespace {

GLuint storage(GLenum format, int width, int height, int samples) {
    GLuint renderbuffer = 0;
    glGenRenderbuffers(1, &renderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, renderbuffer);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, format, width, height);
    return renderbuffer;
}

GLuint framebufferWith(GLuint color, GLuint depth) {
    GLuint framebuffer = 0;
    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, color);
    if (depth) {
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    }
    bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!complete) {
        throw std::runtime_error("Не удалось создать буфер кадра");
    }
    return framebuffer;
}

}

RenderTarget::RenderTarget(int width, int height, int samples) : width_(width), height_(height) {
    GLint supported = 0;
    glGetIntegerv(GL_MAX_SAMPLES, &supported);
    samples_ = std::clamp(samples, 0, static_cast<int>(supported));
    color_ = storage(GL_RGBA8, width, height, samples_);
    depth_ = storage(GL_DEPTH_COMPONENT24, width, height, samples_);
    resolvedColor_ = storage(GL_RGBA8, width, height, 0);
    multisampled_ = framebufferWith(color_, depth_);
    resolved_ = framebufferWith(resolvedColor_, 0);
}

RenderTarget::~RenderTarget() {
    glDeleteFramebuffers(1, &resolved_);
    glDeleteFramebuffers(1, &multisampled_);
    GLuint renderbuffers[] = {color_, depth_, resolvedColor_};
    glDeleteRenderbuffers(3, renderbuffers);
}

std::vector<std::uint8_t> RenderTarget::readPixels() const {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, multisampled_);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, resolved_);
    glBlitFramebuffer(0, 0, width_, height_, 0, 0, width_, height_, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width_ * height_ * 4));
    glBindFramebuffer(GL_READ_FRAMEBUFFER, resolved_);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width_, height_, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return pixels;
}

}
