#ifndef MINIGIT_DS_MERKLETREE_HPP
#define MINIGIT_DS_MERKLETREE_HPP

#include "core/ObjectStore.hpp"
#include "ds/HashTable.hpp"

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace minigit {

/**
 * Node in our N-ary Merkle Tree representing a directory snapshot.
 *  - Leaf node (isDirectory == false): represents a file blob; `hash` is its blob SHA-256.
 *  - Internal node (isDirectory == true): represents a directory; `hash` is computed
 *    bottom-up from its sorted children's types, hashes, and names.
 */
struct TreeNode {
    std::string name;
    bool isDirectory = false;
    std::string hash;
    std::vector<std::unique_ptr<TreeNode>> children;

    TreeNode(std::string nodeName, bool isDir, std::string nodeHash = "")
        : name(std::move(nodeName)), isDirectory(isDir), hash(std::move(nodeHash)) {}
};

class MerkleTree {
public:
    /**
     * Builds an in-memory N-ary Merkle Tree from staged (relativePath, blobHash) pairs
     * and computes every directory node's hash bottom-up.
     */
    static std::unique_ptr<TreeNode> buildFromEntries(
        const std::vector<std::pair<std::string, std::string>>& entries
    );

    /**
     * Persists all directory tree nodes into `store` (.mygit/objects/)
     * and returns the root tree's SHA-256 hash.
     */
    static std::string persist(const TreeNode& root, const ObjectStore& store);

    /**
     * Reconstructs the full N-ary Merkle Tree from `rootTreeHash` stored in `store`.
     */
    static std::unique_ptr<TreeNode> load(
        const std::string& rootTreeHash,
        const ObjectStore& store
    );

    /**
     * Flattens a Merkle Tree into a HashTable mapping relativePath -> blobHash.
     * Used by status, checkout, and 3-way merge.
     */
    static HashTable<std::string, std::string> flatten(const TreeNode& root);

    /** Serializes a single directory node's immediate children in deterministic sorted order. */
    static std::string serializeDirectory(const TreeNode& dirNode);
};

} // namespace minigit

#endif // MINIGIT_DS_MERKLETREE_HPP
