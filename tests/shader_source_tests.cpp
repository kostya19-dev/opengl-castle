#include "check.hpp"
#include "gl/shader_source.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>

using namespace castle;

namespace {

class TemporaryDirectory {
  public:
    TemporaryDirectory() : path_(std::filesystem::temp_directory_path() / "castle-shader-tests") {
        std::filesystem::remove_all(path_);
        std::filesystem::create_directories(path_);
    }
    ~TemporaryDirectory() {
        std::filesystem::remove_all(path_);
    }

    std::filesystem::path write(const std::string &name, const std::string &text) const {
        std::filesystem::path file = path_ / name;
        std::ofstream(file) << text;
        return file;
    }

  private:
    std::filesystem::path path_;
};

bool throws(const std::filesystem::path &path) {
    try {
        loadShaderSource(path);
    } catch (const std::runtime_error &) {
        return true;
    }
    return false;
}

}

int main() {
    return check::run({
        {"nested includes are expanded in place",
         [] {
             TemporaryDirectory directory;
             directory.write("inner.glsl", "float inner;\n");
             directory.write("outer.glsl", "#include \"inner.glsl\"\nfloat outer;\n");
             auto main = directory.write("main.frag",
                                         "#version 330 core\n  #include \"outer.glsl\"\nvoid main() {}\n");
             check::that(loadShaderSource(main) ==
                             "#version 330 core\nfloat inner;\nfloat outer;\nvoid main() {}\n",
                         "unexpected expansion");
         }},
        {"missing include is reported",
         [] {
             TemporaryDirectory directory;
             check::that(throws(directory.write("main.frag", "#include \"absent.glsl\"\n")), "no error");
         }},
        {"include cycle is reported",
         [] {
             TemporaryDirectory directory;
             directory.write("a.glsl", "#include \"b.glsl\"\n");
             directory.write("b.glsl", "#include \"a.glsl\"\n");
             check::that(throws(directory.write("main.frag", "#include \"a.glsl\"\n")), "cycle not detected");
         }},
        {"project shaders resolve",
         [] {
             for (const char *name : {"scene.frag", "scene.vert", "sky.frag", "sky.vert"}) {
                 std::string source = loadShaderSource(std::filesystem::path(CASTLE_SHADER_DIR) / name);
                 check::that(source.find("#include") == std::string::npos,
                             std::string("unresolved in ") + name);
             }
         }},
    });
}
