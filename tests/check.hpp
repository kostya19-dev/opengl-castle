#pragma once

#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace check {

struct Case {
    std::string name;
    std::function<void()> body;
};

class Failure {
  public:
    explicit Failure(std::string message) : message_(std::move(message)) {}
    const std::string &message() const {
        return message_;
    }

  private:
    std::string message_;
};

inline void that(bool condition, const std::string &message) {
    if (!condition) {
        throw Failure(message);
    }
}

inline int run(const std::vector<Case> &cases) {
    int failed = 0;
    for (const Case &test : cases) {
        try {
            test.body();
            std::cout << "PASS " << test.name << '\n';
        } catch (const Failure &failure) {
            ++failed;
            std::cout << "FAIL " << test.name << ": " << failure.message() << '\n';
        }
    }
    std::cout << cases.size() - static_cast<std::size_t>(failed) << '/' << cases.size() << " passed\n";
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

}
