#include "render/screenshot.hpp"

#include <stdexcept>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

namespace castle {

void savePng(const std::filesystem::path &path, int width, int height,
             const std::vector<std::uint8_t> &rgba) {
    stbi_flip_vertically_on_write(1);
    if (!stbi_write_png(path.string().c_str(), width, height, 4, rgba.data(), width * 4)) {
        throw std::runtime_error("Не удалось сохранить " + path.string());
    }
}

}
