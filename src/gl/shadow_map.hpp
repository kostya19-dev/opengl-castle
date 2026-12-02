#pragma once

#include <GL/glew.h>

namespace castle {

class ShadowMap {
  public:
    explicit ShadowMap(int size);
    ~ShadowMap();
    ShadowMap(const ShadowMap &) = delete;
    ShadowMap &operator=(const ShadowMap &) = delete;

    void bindForWriting() const;
    void bindTexture(int unit) const;

  private:
    int size_;
    GLuint framebuffer_ = 0;
    GLuint depth_ = 0;
};

}
