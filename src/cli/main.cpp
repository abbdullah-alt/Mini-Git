#include "core/FsUtils.hpp"
#include "core/Hash.hpp"

#include <iostream>
#include <string>

namespace {

void printUsage() {
    std::cout
        << "MiniGit - Data Structures VCS (C++17)\n"
        << "Usage: minigit <command> [args...]\n\n"
        << "Commands (coming in Phases 3-4):\n"
        << "  init                  Initialize a new .mygit repository\n"
        << "  add <path>            Stage file(s) for commit\n"
        << "  commit -m <msg>       Record staged snapshot to the Commit DAG\n"
        << "  status                Show working tree & staging status\n"
        << "  log                   Display commit history\n"
        << "  checkout <ref>        Switch branches or restore a commit\n"
        << "  branch [name]         List or create branches\n"
        << "  merge <branch>        Merge a branch using Commit DAG LCA\n"
        << "  diff [file]           Show line-by-line LCS diff\n\n"
        << "Utility commands (Phase 1):\n"
        << "  hash <file>           Compute SHA-256 blob hash of a file\n"
        << "  --help                Show this help message\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 0;
    }

    const std::string cmd = argv[1];

    if (cmd == "--help" || cmd == "-h" || cmd == "help") {
        printUsage();
        return 0;
    }

    if (cmd == "hash") {
        if (argc < 3) {
            std::cerr << "Error: missing file path. Usage: minigit hash <file>\n";
            return 1;
        }
        try {
            std::string content = minigit::FsUtils::readFile(argv[2]);
            std::string digest = minigit::hashObject("blob", content);
            std::cout << digest << "  " << minigit::FsUtils::normalizePath(argv[2]) << "\n";
            return 0;
        } catch (const std::exception& ex) {
            std::cerr << "Error: " << ex.what() << "\n";
            return 1;
        }
    }

    std::cerr << "Unknown or not-yet-implemented command: '" << cmd << "'\n"
              << "Run 'minigit --help' for available commands.\n";
    return 1;
}
