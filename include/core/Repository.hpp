#ifndef MINIGIT_CORE_REPOSITORY_HPP
#define MINIGIT_CORE_REPOSITORY_HPP

#include "core/Index.hpp"
#include "core/ObjectStore.hpp"
#include "ds/CommitDAG.hpp"
#include "ds/MerkleTree.hpp"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace minigit {

/**
 * Structured status snapshot comparing:
 *   1. HEAD commit's Merkle Tree
 *   2. Staging Index (.mygit/index)
 *   3. Working Directory on disk
 *
 * Returning structured vectors lets both the CLI and Raylib GUI render status cleanly.
 */
struct StatusReport {
    std::string branch; // Branch name or "(detached HEAD)"
    std::string headHash;

    std::vector<std::string> stagedNew;
    std::vector<std::string> stagedModified;
    std::vector<std::string> stagedDeleted;

    std::vector<std::string> modifiedNotStaged;
    std::vector<std::string> deletedNotStaged;
    std::vector<std::string> untracked;

    bool hasStagedChanges() const {
        return !stagedNew.empty() || !stagedModified.empty() || !stagedDeleted.empty();
    }

    bool isClean() const {
        return !hasStagedChanges() && modifiedNotStaged.empty() &&
               deletedNotStaged.empty() && untracked.empty();
    }
};

/**
 * High-level MiniGit Repository controller.
 * Coordinates HashTable Index, ObjectStore, MerkleTree, and CommitDAG
 * for both minigit.exe (CLI) and minigit_gui.exe (Raylib GUI).
 */
class Repository {
private:
    std::filesystem::path root_;
    ObjectStore store_;
    CommitDAG dag_;

    void requireInitialized() const;
    HashTable<std::string, std::string> loadCommitFiles(const std::string& commitHash) const;

public:
    explicit Repository(const std::filesystem::path& root);

    const std::filesystem::path& root() const { return root_; }
    const ObjectStore& store() const { return store_; }
    const CommitDAG& dag() const { return dag_; }
    CommitDAG& dag() { return dag_; }

    bool isInitialized() const;

    /** Initializes .mygit/ structure and sets HEAD -> refs/heads/main. */
    void init();

    /**
     * Stages a single file, a directory, or "." (entire working tree).
     * Returns the list of staged relative file paths.
     */
    std::vector<std::string> add(const std::string& pathArg);

    /**
     * Builds a MerkleTree from the staging index, creates a Commit in the DAG,
     * and advances the current branch (or detached HEAD). Returns new commit hash.
     */
    std::string commit(const std::string& message);

    /** Computes working-tree vs. index vs. HEAD status report. */
    StatusReport status() const;

    /** Traverses the Commit DAG backwards from HEAD (BFS). */
    std::vector<Commit> log(std::size_t maxCount = 0) const;

    /**
     * Restores working directory and index to a branch or commit hash/prefix.
     * Updates HEAD (branch switch or detached HEAD). Returns resolved commit hash.
     */
    std::string checkout(const std::string& target);
};

} // namespace minigit

#endif // MINIGIT_CORE_REPOSITORY_HPP
