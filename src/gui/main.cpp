#include "gui/App.hpp"

#include <filesystem>
#include <string>

int main(int argc, char* argv[]) {
    std::string initialPath = (argc >= 2)
        ? std::string(argv[1])
        : std::filesystem::current_path().string();

    minigit::gui::App app(initialPath);
    app.run();
    return 0;
}
