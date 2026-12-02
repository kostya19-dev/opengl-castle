#include "app.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

constexpr std::string_view usage =
    "Использование: castle [--screenshot FILE] [--width N] [--height N] [--time T] [--hour H] [--benchmark "
    "FRAMES]\n"
    "Мышь: вращение, колесо: приближение, Space: автоповорот, R: сброс камеры,\n"
    "T: смена дня и ночи, [ и ]: час назад и вперёд, P: сохранить кадр, Esc: выход\n";

castle::Options parseOptions(int argc, char **argv) {
    castle::Options options;
    for (int i = 1; i < argc; ++i) {
        std::string_view flag = argv[i];
        if (flag == "--help") {
            std::cout << usage;
            std::exit(0);
        }
        if (i + 1 >= argc) {
            throw std::invalid_argument("Не указано значение для " + std::string(flag));
        }
        std::string value = argv[++i];
        if (flag == "--screenshot") {
            options.screenshot = value;
        } else if (flag == "--width") {
            options.width = std::stoi(value);
        } else if (flag == "--height") {
            options.height = std::stoi(value);
        } else if (flag == "--hour") {
            options.hour = std::stof(value);
        } else if (flag == "--benchmark") {
            options.benchmarkFrames = std::stoi(value);
        } else if (flag == "--time") {
            options.time = std::stof(value);
        } else {
            throw std::invalid_argument("Неизвестный параметр " + std::string(flag));
        }
    }
    if (options.benchmarkFrames && *options.benchmarkFrames < 1) {
        throw std::invalid_argument("Число кадров для замера должно быть положительным");
    }
    if (options.width < 16 || options.height < 16) {
        throw std::invalid_argument("Размер кадра должен быть не меньше 16x16");
    }
    return options;
}

}

int main(int argc, char **argv) {
    try {
        castle::App app(parseOptions(argc, argv));
        return app.run();
    } catch (const std::exception &error) {
        std::cerr << "Ошибка: " << error.what() << '\n' << usage;
        return 1;
    }
}
