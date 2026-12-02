#pragma once

#include <GL/glew.h>
#include <cstdint>
#include <vector>

namespace castle {

class RenderTarget {
  public:
    RenderTarget(int width, int height, int samples = 4);
    ~RenderTarget();
    RenderTarget(const RenderTarget &) = delete;
    RenderTarget &operator=(const RenderTarget &) = delete;

    GLuint framebuffer() const {
        return multisampled_;
    }
    int samples() const {
        return samples_;
    }
    std::vector<std::uint8_t> readPixels() const;

  private:
    int width_;
    int height_;
    int samples_;
    GLuint multisampled_ = 0;
    GLuint resolved_ = 0;
    GLuint color_ = 0;
    GLuint depth_ = 0;
    GLuint resolvedColor_ = 0;
};

}
