#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace castle {

void savePng(const std::filesystem::path &path, int width, int height, const std::vector<std::uint8_t> &rgba);

}
