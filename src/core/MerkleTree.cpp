#include "ds/MerkleTree.hpp"
#include "core/Hash.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace minigit {
namespace {

std::vector<std::string> splitPath(const std::string& relPath) {
    std::vector<std::string> parts;
    std::istringstream iss(relPath);
    std::string segment;
    while (std::getline(iss, segment, '/')) {
        if (!segment.empty() && segment != ".") {
            parts.push_back(segment);
        }
    }
    return parts;
}

TreeNode* findOrCreateChildDir(TreeNode* parent, const std::string& dirName) {
    for (auto& child : parent->children) {
        if (child->isDirectory && child->name == dirName) {
            return child.get();
        }
    }
    parent->children.push_back(std::make_unique<TreeNode>(dirName, true));
    return parent->children.back().get();
}

void computeHashesBottomUp(TreeNode& node) {
    if (!node.isDirectory) {
        return;
    }

    // Sort children alphabetically so the Merkle hash is 100% deterministic
    std::sort(node.children.begin(), node.children.end(),
              [](const std::unique_ptr<TreeNode>& a, const std::unique_ptr<TreeNode>& b) {
                  return a->name < b->name;
              });

    for (auto& child : node.children) {
        computeHashesBottomUp(*child);
    }

    std::string serialized = MerkleTree::serializeDirectory(node);
    node.hash = hashObject("tree", serialized);
}

void persistRecursive(const TreeNode& node, const ObjectStore& store) {
    if (!node.isDirectory) {
        return;
    }
    for (const auto& child : node.children) {
        if (child->isDirectory) {
            persistRecursive(*child, store);
        }
    }
    store.writeObject("tree", MerkleTree::serializeDirectory(node));
}

std::unique_ptr<TreeNode> loadRecursive(
    const std::string& name,
    const std::string& treeHash,
    const ObjectStore& store
) {
    ObjectRecord rec = store.readObject(treeHash);
    if (rec.type != "tree") {
        throw std::runtime_error("Expected tree object, got '" + rec.type + "' for " + treeHash);
    }

    auto dirNode = std::make_unique<TreeNode>(name, true, treeHash);
    std::istringstream iss(rec.content);
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        // Format: "<blob|tree> <hash> <name>"
        std::size_t firstSpace = line.find(' ');
        if (firstSpace == std::string::npos) continue;
        std::size_t secondSpace = line.find(' ', firstSpace + 1);
        if (secondSpace == std::string::npos) continue;

        std::string kind = line.substr(0, firstSpace);
        std::string childHash = line.substr(firstSpace + 1, secondSpace - firstSpace - 1);
        std::string childName = line.substr(secondSpace + 1);

        if (kind == "tree") {
            dirNode->children.push_back(loadRecursive(childName, childHash, store));
        } else {
            dirNode->children.push_back(std::make_unique<TreeNode>(childName, false, childHash));
        }
    }
    return dirNode;
}

void flattenRecursive(
    const TreeNode& node,
    const std::string& prefix,
    HashTable<std::string, std::string>& out
) {
    for (const auto& child : node.children) {
        std::string childPath = prefix.empty() ? child->name : (prefix + "/" + child->name);
        if (child->isDirectory) {
            flattenRecursive(*child, childPath, out);
        } else {
            out.insert(childPath, child->hash);
        }
    }
}

} // namespace

std::string MerkleTree::serializeDirectory(const TreeNode& dirNode) {
    std::ostringstream oss;
    for (const auto& child : dirNode.children) {
        oss << (child->isDirectory ? "tree " : "blob ")
            << child->hash << " " << child->name << "\n";
    }
    return oss.str();
}

std::unique_ptr<TreeNode> MerkleTree::buildFromEntries(
    const std::vector<std::pair<std::string, std::string>>& entries
) {
    auto root = std::make_unique<TreeNode>(".", true);

    for (const auto& pair : entries) {
        const std::vector<std::string> parts = splitPath(pair.first);
        if (parts.empty()) {
            continue;
        }
        TreeNode* curr = root.get();
        for (std::size_t i = 0; i + 1 < parts.size(); ++i) {
            curr = findOrCreateChildDir(curr, parts[i]);
        }
        // Replace if duplicate leaf name exists, else append
        const std::string& fileName = parts.back();
        bool updated = false;
        for (auto& child : curr->children) {
            if (!child->isDirectory && child->name == fileName) {
                child->hash = pair.second;
                updated = true;
                break;
            }
        }
        if (!updated) {
            curr->children.push_back(std::make_unique<TreeNode>(fileName, false, pair.second));
        }
    }

    computeHashesBottomUp(*root);
    return root;
}

std::string MerkleTree::persist(const TreeNode& root, const ObjectStore& store) {
    persistRecursive(root, store);
    return root.hash;
}

std::unique_ptr<TreeNode> MerkleTree::load(
    const std::string& rootTreeHash,
    const ObjectStore& store
) {
    return loadRecursive(".", rootTreeHash, store);
}

HashTable<std::string, std::string> MerkleTree::flatten(const TreeNode& root) {
    HashTable<std::string, std::string> result;
    flattenRecursive(root, "", result);
    return result;
}

} // namespace minigit
