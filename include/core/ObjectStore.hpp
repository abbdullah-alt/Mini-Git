#ifndef MINIGIT_CORE_OBJECTSTORE_HPP
#define MINIGIT_CORE_OBJECTSTORE_HPP

#include <filesystem>
#include <string>

namespace minigit {

struct ObjectRecord {
    std::string type;     // "blob", "tree", or "commit"
    std::string content;  // Raw payload
};

/**
 * Content-addressable object store backed by .mygit/objects/<hash>.
 * Plain-text envelope format makes objects human-inspectable for debugging & viva demos.
 */
class ObjectStore {
private:
    std::filesystem::path objectsDir_;

public:
    explicit ObjectStore(const std::filesystem::path& repoRoot);

    /**
     * Computes hashObject(type, content) and writes the object to .mygit/objects/<hash>
     * if it does not already exist (automatic content deduplication).
     */
    std::string writeObject(const std::string& type, const std::string& content) const;

    /** Reads and parses an object by its full hash (or unique prefix). */
    ObjectRecord readObject(const std::string& hashOrPrefix) const;

    /** Checks whether an object with exact `hash` exists in the store. */
    bool exists(const std::string& hash) const;

    /**
     * Resolves a full or abbreviated hex hash prefix to the unique full hash.
     * Returns empty string if not found, or throws if ambiguous.
     */
    std::string resolveHash(const std::string& hashOrPrefix) const;

    const std::filesystem::path& objectsDir() const { return objectsDir_; }
};

} // namespace minigit

#endif // MINIGIT_CORE_OBJECTSTORE_HPP
