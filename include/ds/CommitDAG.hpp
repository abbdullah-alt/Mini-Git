#ifndef MINIGIT_DS_COMMITDAG_HPP
#define MINIGIT_DS_COMMITDAG_HPP

#include "core/ObjectStore.hpp"
#include "ds/HashTable.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace minigit {

/**
 * Node in the Commit Directed Acyclic Graph (DAG).
 *  - Root commit: 0 parents
 *  - Normal commit: 1 parent
 *  - Merge commit: 2 parents
 */
struct Commit {
    std::string hash;
    std::string treeHash;
    std::vector<std::string> parents;
    std::string timestamp;
    std::string message;
};

/**
 * Commit Directed Acyclic Graph (DAG) + Ref Manager (.mygit/HEAD & .mygit/refs/heads/).
 * Uses our custom HashTable for O(1) commit node caching and visited-set lookups during BFS.
 */
class CommitDAG {
private:
    std::filesystem::path repoRoot_;
    ObjectStore store_;
    mutable HashTable<std::string, Commit> cache_;

    std::filesystem::path headPath() const;
    std::filesystem::path refsHeadsDir() const;

public:
    explicit CommitDAG(const std::filesystem::path& repoRoot);

    // --- Commit Serialization & Object Access ---
    static std::string serializeCommit(const Commit& commit);
    static Commit parseCommit(const std::string& hash, const std::string& rawContent);
    static std::string currentTimestamp();

    /** Creates and persists a new commit node in .mygit/objects/, returning its hash. */
    std::string createCommit(
        const std::string& treeHash,
        const std::vector<std::string>& parents,
        const std::string& message,
        const std::string& timestampOverride = ""
    );

    /** Loads a commit by full hash or unique prefix (cached in our custom HashTable). */
    Commit getCommit(const std::string& hashOrPrefix) const;

    // --- HEAD & Branch Reference Management ---
    std::string readHeadRaw() const;
    bool isDetachedHead() const;
    std::string currentBranch() const;      // Empty string if detached HEAD
    std::string headCommitHash() const;     // Empty string if no commits yet

    void setHeadBranch(const std::string& branchName) const;
    void setHeadDetached(const std::string& commitHash) const;

    bool branchExists(const std::string& branchName) const;
    std::string getBranchCommit(const std::string& branchName) const;
    void setBranchCommit(const std::string& branchName, const std::string& commitHash) const;
    std::vector<std::string> listBranches() const;

    /** Resolves "HEAD", a branch name, or a commit hash/prefix to a full commit hash ("" if not found). */
    std::string resolveRef(const std::string& refOrHash) const;

    // --- Graph Traversal Algorithms (BFS / Ancestry / LCA) ---
    /** BFS traversal backwards from `startHash` (used by `log`). */
    std::vector<Commit> historyBFS(const std::string& startHash) const;

    /** BFS mapping every ancestor commitHash -> shortest hop distance from `startHash`. */
    HashTable<std::string, int> ancestorsWithDistance(const std::string& startHash) const;

    /** Returns true if `candidateAncestor` is reachable by following parent edges from `descendant`. */
    bool isAncestor(const std::string& candidateAncestor, const std::string& descendant) const;

    /**
     * Finds the Lowest Common Ancestor (LCA) of two commits in the Commit DAG.
     * Used as the base snapshot for 3-way merges. Returns "" if no common ancestor exists.
     */
    std::string findLCA(const std::string& commitA, const std::string& commitB) const;

    /** Returns all commits reachable from every branch and HEAD (used by the Raylib DAG visualizer). */
    std::vector<Commit> allReachableCommits() const;
};

} // namespace minigit

#endif // MINIGIT_DS_COMMITDAG_HPP
