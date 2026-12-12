#ifndef MINIGIT_CORE_INDEX_HPP
#define MINIGIT_CORE_INDEX_HPP

#include "ds/HashTable.hpp"

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace minigit {

/**
 * Staging area (.mygit/index) backed by our custom HashTable.
 * Maps normalized relative file paths -> SHA-256 blob hashes.
 */
class Index {
private:
    std::filesystem::path indexPath_;
    HashTable<std::string, std::string> entries_;

public:
    explicit Index(const std::filesystem::path& repoRoot);

    /** Loads staging entries from .mygit/index (no-op if file does not exist yet). */
    void load();

    /** Persists staging entries sorted by path to .mygit/index in plain text. */
    void save() const;

    void stage(const std::string& relativePath, const std::string& blobHash);
    bool unstage(const std::string& relativePath);
    bool contains(const std::string& relativePath) const;
    std::string getHash(const std::string& relativePath) const;
    void clear();

    std::size_t size() const;
    bool empty() const;

    /** Returns all staged (path, blobHash) pairs sorted alphabetically by path. */
    std::vector<std::pair<std::string, std::string>> sortedEntries() const;

    const HashTable<std::string, std::string>& table() const { return entries_; }
};

} // namespace minigit

#endif // MINIGIT_CORE_INDEX_HPP
