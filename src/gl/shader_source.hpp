#pragma once

#include <filesystem>
#include <string>

namespace castle {

std::string loadShaderSource(const std::filesystem::path &path);

}
