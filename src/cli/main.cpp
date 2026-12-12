#include "core/FsUtils.hpp"
#include "core/Hash.hpp"
#include "core/Repository.hpp"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

void printUsage() {
    std::cout
        << "MiniGit - Data Structures VCS (C++17)\n"
        << "Usage: minigit <command> [args...]\n\n"
        << "MVP Commands:\n"
        << "  init                  Initialize a new .mygit repository\n"
        << "  add <path | .>        Stage file(s) or directory for commit\n"
        << "  commit -m <msg>       Record staged snapshot to the Commit DAG\n"
        << "  status                Show working tree & staging status\n"
        << "  log [-n <count>]      Display commit history (BFS on Commit DAG)\n"
        << "  checkout <ref>        Switch branches or restore a commit snapshot\n\n"
        << "Coming in Phase 4:\n"
        << "  branch [name]         List or create branches\n"
        << "  merge <branch>        Merge a branch using Commit DAG LCA\n"
        << "  diff [file]           Show line-by-line LCS diff\n\n"
        << "Utility:\n"
        << "  hash <file>           Compute SHA-256 blob hash of a file\n"
        << "  --help                Show this help message\n";
}

void printStatus(const minigit::StatusReport& report) {
    std::cout << "On branch " << report.branch;
    if (!report.headHash.empty()) {
        std::cout << " (HEAD: " << minigit::shortHash(report.headHash) << ")";
    } else {
        std::cout << " (no commits yet)";
    }
    std::cout << "\n";

    if (report.isClean()) {
        std::cout << "Nothing to commit, working tree clean.\n";
        return;
    }

    if (report.hasStagedChanges()) {
        std::cout << "\nChanges to be committed:\n";
        for (const auto& f : report.stagedNew)      std::cout << "  new file:   " << f << "\n";
        for (const auto& f : report.stagedModified) std::cout << "  modified:   " << f << "\n";
        for (const auto& f : report.stagedDeleted)  std::cout << "  deleted:    " << f << "\n";
    }

    if (!report.modifiedNotStaged.empty() || !report.deletedNotStaged.empty()) {
        std::cout << "\nChanges not staged for commit:\n";
        for (const auto& f : report.modifiedNotStaged) std::cout << "  modified:   " << f << "\n";
        for (const auto& f : report.deletedNotStaged)  std::cout << "  deleted:    " << f << "\n";
    }

    if (!report.untracked.empty()) {
        std::cout << "\nUntracked files:\n";
        for (const auto& f : report.untracked) std::cout << "  untracked:  " << f << "\n";
    }
}

void printLog(const std::vector<minigit::Commit>& commits) {
    if (commits.empty()) {
        std::cout << "No commits yet.\n";
        return;
    }
    for (const auto& c : commits) {
        std::cout << "commit " << c.hash << "\n";
        if (!c.parents.empty()) {
            std::cout << "Parent:";
            for (const auto& p : c.parents) {
                std::cout << " " << minigit::shortHash(p);
            }
            std::cout << "\n";
        }
        std::cout << "Tree:   " << minigit::shortHash(c.treeHash) << "\n";
        std::cout << "Date:   " << c.timestamp << "\n\n";
        std::cout << "    " << c.message << "\n\n";
    }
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

    try {
        minigit::Repository repo(std::filesystem::current_path());

        if (cmd == "init") {
            repo.init();
            std::cout << "Initialized empty MiniGit repository in "
                      << (repo.root() / ".mygit").string() << "\n";
            return 0;
        }

        if (cmd == "add") {
            if (argc < 3) {
                std::cerr << "Usage: minigit add <path | .>\n";
                return 1;
            }
            std::size_t total = 0;
            for (int i = 2; i < argc; ++i) {
                auto staged = repo.add(argv[i]);
                for (const auto& p : staged) {
                    std::cout << "Staged: " << p << "\n";
                    ++total;
                }
            }
            if (total == 0) {
                std::cout << "No files matched to stage.\n";
            }
            return 0;
        }

        if (cmd == "commit") {
            std::string message;
            if (argc >= 4 && std::string(argv[2]) == "-m") {
                message = argv[3];
            } else if (argc >= 3 && std::string(argv[2]) != "-m") {
                message = argv[2];
            } else {
                std::cerr << "Usage: minigit commit -m \"<message>\"\n";
                return 1;
            }
            std::string hash = repo.commit(message);
            std::cout << "[" << (repo.dag().isDetachedHead() ? "detached" : repo.dag().currentBranch())
                      << " " << minigit::shortHash(hash) << "] " << message << "\n";
            return 0;
        }

        if (cmd == "status") {
            printStatus(repo.status());
            return 0;
        }

        if (cmd == "log") {
            std::size_t limit = 0;
            if (argc >= 4 && std::string(argv[2]) == "-n") {
                limit = static_cast<std::size_t>(std::stoul(argv[3]));
            }
            printLog(repo.log(limit));
            return 0;
        }

        if (cmd == "checkout") {
            if (argc < 3) {
                std::cerr << "Usage: minigit checkout <branch | commitHash>\n";
                return 1;
            }
            std::string target = argv[2];
            std::string resolved = repo.checkout(target);
            if (repo.dag().isDetachedHead()) {
                std::cout << "HEAD is now at " << minigit::shortHash(resolved)
                          << " (detached HEAD)\n";
            } else {
                std::cout << "Switched to branch '" << target << "' ("
                          << minigit::shortHash(resolved) << ")\n";
            }
            return 0;
        }

        if (cmd == "hash") {
            if (argc < 3) {
                std::cerr << "Usage: minigit hash <file>\n";
                return 1;
            }
            std::string content = minigit::FsUtils::readFile(argv[2]);
            std::string digest = minigit::hashObject("blob", content);
            std::cout << digest << "  " << minigit::FsUtils::normalizePath(argv[2]) << "\n";
            return 0;
        }

        std::cerr << "Unknown command: '" << cmd << "'\n"
                  << "Run 'minigit --help' for available commands.\n";
        return 1;

    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}
