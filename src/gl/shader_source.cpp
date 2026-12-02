#include "gl/shader_source.hpp"

#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace castle {

namespace {

const std::regex includeLine(R"re(^\s*#include\s+"([^"]+)"\s*$)re");

std::string expand(const std::filesystem::path &path, std::vector<std::filesystem::path> &stack) {
    std::filesystem::path canonical = std::filesystem::weakly_canonical(path);
    for (const auto &open : stack) {
        if (open == canonical) {
            throw std::runtime_error("Циклическое подключение шейдера " + path.filename().string());
        }
    }
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Не удалось открыть шейдер " + path.string());
    }
    stack.push_back(canonical);
    std::ostringstream result;
    std::string line;
    std::smatch match;
    while (std::getline(file, line)) {
        if (std::regex_match(line, match, includeLine)) {
            result << expand(path.parent_path() / match[1].str(), stack);
        } else {
            result << line << '\n';
        }
    }
    stack.pop_back();
    return result.str();
}

}

std::string loadShaderSource(const std::filesystem::path &path) {
    std::vector<std::filesystem::path> stack;
    return expand(path, stack);
}

}
