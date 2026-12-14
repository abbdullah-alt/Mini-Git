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
        << "Commands:\n"
        << "  init                  Initialize a new .mygit repository\n"
        << "  add <path | .>        Stage file(s) or directory for commit\n"
        << "  commit -m <msg>       Record staged snapshot to the Commit DAG\n"
        << "  status                Show working tree & staging status\n"
        << "  log [-n <count>]      Display commit history (BFS on Commit DAG)\n"
        << "  checkout <ref>        Switch branches or restore a commit snapshot\n"
        << "  branch [name]         List branches or create a new branch\n"
        << "  merge <branch>        Merge a branch (fast-forward or 3-way LCA)\n"
        << "  diff [file | a b]     Show line-by-line LCS diff\n"
        << "  stash [pop|list|msg]  Save or restore uncommitted changes (Stack)\n"
        << "  tag [name] [ref]      List lightweight tags or tag a commit\n\n"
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

        if (cmd == "branch") {
            if (argc < 3) {
                auto branches = repo.listBranches();
                std::string current = repo.dag().currentBranch();
                if (branches.empty()) {
                    std::cout << "No branches yet (make an initial commit first).\n";
                } else {
                    for (const auto& b : branches) {
                        std::string tip = repo.dag().getBranchCommit(b);
                        std::cout << (b == current ? "* " : "  ")
                                  << b << " (" << minigit::shortHash(tip) << ")\n";
                    }
                }
                return 0;
            }
            repo.createBranch(argv[2]);
            std::cout << "Created branch '" << argv[2] << "' at "
                      << minigit::shortHash(repo.dag().headCommitHash()) << "\n";
            return 0;
        }

        if (cmd == "merge") {
            if (argc < 3) {
                std::cerr << "Usage: minigit merge <branch>\n";
                return 1;
            }
            std::string targetBranch = argv[2];
            auto res = repo.merge(targetBranch);
            switch (res.kind) {
                case minigit::MergeKind::AlreadyUpToDate:
                    std::cout << "Already up to date.\n";
                    break;
                case minigit::MergeKind::FastForward:
                    std::cout << "Fast-forward merge to " << minigit::shortHash(res.commitHash)
                              << " (LCA: " << minigit::shortHash(res.lcaHash) << ")\n";
                    break;
                case minigit::MergeKind::ThreeWayClean:
                    std::cout << "3-way merge succeeded! Commit " << minigit::shortHash(res.commitHash)
                              << " (LCA: " << minigit::shortHash(res.lcaHash) << ")\n";
                    break;
                case minigit::MergeKind::ThreeWayConflict:
                    std::cout << "3-way merge completed with CONFLICTS in Commit "
                              << minigit::shortHash(res.commitHash)
                              << " (LCA: " << minigit::shortHash(res.lcaHash) << "):\n";
                    for (const auto& f : res.conflicts) {
                        std::cout << "  CONFLICT: " << f << "\n";
                    }
                    std::cout << "Resolve conflict markers (<<<<<<< / ======= / >>>>>>>) and commit.\n";
                    break;
            }
            return 0;
        }

        if (cmd == "diff") {
            std::vector<minigit::FileDiff> diffs;
            if (argc == 2) {
                diffs = repo.diffWorking();
            } else if (argc == 3) {
                diffs = repo.diffWorking(argv[2]);
            } else {
                std::string fileFilter = (argc >= 5) ? argv[4] : "";
                diffs = repo.diffCommits(argv[2], argv[3], fileFilter);
            }
            if (diffs.empty()) {
                std::cout << "No differences.\n";
            } else {
                for (const auto& d : diffs) {
                    std::cout << minigit::Diff::formatUnified(d) << "\n";
                }
            }
            return 0;
        }

        if (cmd == "stash") {
            if (argc >= 3 && std::string(argv[2]) == "pop") {
                auto popped = repo.stashPop();
                std::cout << "Popped stash: " << popped.message
                          << " (" << minigit::shortHash(popped.treeHash) << ")\n";
            } else if (argc >= 3 && std::string(argv[2]) == "list") {
                auto stashes = repo.listStashes();
                if (stashes.empty()) {
                    std::cout << "Stash stack is empty.\n";
                } else {
                    for (std::size_t i = 0; i < stashes.size(); ++i) {
                        std::cout << "stash@{" << i << "}: [" << stashes[i].branch << "] "
                                  << stashes[i].message << " (" << stashes[i].timestamp << ")\n";
                    }
                }
            } else {
                std::string msg;
                for (int i = 2; i < argc; ++i) {
                    if (i > 2) msg += " ";
                    msg += argv[i];
                }
                auto pushed = repo.stashPush(msg);
                std::cout << "Saved working directory to stash: " << pushed.message
                          << " (" << minigit::shortHash(pushed.treeHash) << ")\n";
            }
            return 0;
        }

        if (cmd == "tag") {
            if (argc == 2 || (argc == 3 && std::string(argv[2]) == "-l")) {
                auto tags = repo.listTags();
                if (tags.empty()) {
                    std::cout << "No tags yet.\n";
                } else {
                    for (const auto& t : tags) {
                        std::cout << t.name << " -> " << minigit::shortHash(t.commitHash) << "\n";
                    }
                }
            } else {
                std::string tagName = argv[2];
                std::string targetRef = (argc >= 4) ? argv[3] : "";
                repo.createTag(tagName, targetRef);
                std::cout << "Created tag '" << tagName << "'\n";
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
