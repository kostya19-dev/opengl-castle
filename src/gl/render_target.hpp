#pragma once

#include <GL/glew.h>
#include <cstdint>
#include <vector>

namespace castle {

class RenderTarget {
  public:
    RenderTarget(int width, int height);
    ~RenderTarget();
    RenderTarget(const RenderTarget &) = delete;
    RenderTarget &operator=(const RenderTarget &) = delete;

    GLuint framebuffer() const {
        return framebuffer_;
    }
    std::vector<std::uint8_t> readPixels() const;

  private:
    int width_;
    int height_;
    GLuint framebuffer_ = 0;
    GLuint color_ = 0;
    GLuint depth_ = 0;
};

}
