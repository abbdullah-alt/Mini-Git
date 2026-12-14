#ifndef MINIGIT_CORE_REPOSITORY_HPP
#define MINIGIT_CORE_REPOSITORY_HPP

#include "core/Diff.hpp"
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

enum class MergeKind {
    AlreadyUpToDate,
    FastForward,
    ThreeWayClean,
    ThreeWayConflict
};

struct MergeResult {
    MergeKind kind = MergeKind::AlreadyUpToDate;
    std::string lcaHash;                // Lowest Common Ancestor found via BFS on CommitDAG
    std::string commitHash;             // Resulting commit hash on current branch
    std::vector<std::string> conflicts; // File paths with conflict markers
};

struct StashEntry {
    std::string treeHash;
    std::string branch;
    std::string timestamp;
    std::string message;
};

struct TagInfo {
    std::string name;
    std::string commitHash;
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

    // --- Phase 4: Branching, 3-Way Merge (LCA) & Diff (LCS) ---
    std::vector<std::string> listBranches() const;
    void createBranch(const std::string& branchName);

    /**
     * Merges `branchName` into current HEAD branch using CommitDAG LCA.
     * Supports fast-forward and 3-way merge (inserting conflict markers if needed).
     */
    MergeResult merge(const std::string& branchName);

    /** Computes LCS line-by-line diff of Working Tree vs. Staging Index. */
    std::vector<FileDiff> diffWorking(const std::string& fileFilter = "") const;

    /** Computes LCS line-by-line diff between two commits/branches. */
    std::vector<FileDiff> diffCommits(
        const std::string& refA,
        const std::string& refB,
        const std::string& fileFilter = ""
    ) const;

    // --- Phase 7: Stash (Custom Stack) & Lightweight Tags ---
    StashEntry stashPush(const std::string& message = "");
    StashEntry stashPop();
    std::vector<StashEntry> listStashes() const;

    void createTag(const std::string& tagName, const std::string& targetRef = "");
    std::vector<TagInfo> listTags() const;
};

} // namespace minigit

#endif // MINIGIT_CORE_REPOSITORY_HPP
