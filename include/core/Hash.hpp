#ifndef MINIGIT_CORE_HASH_HPP
#define MINIGIT_CORE_HASH_HPP

#include <cstddef>
#include <string>

namespace minigit {

/**
 * Computes the 64-character lowercase hexadecimal SHA-256 digest of `data`.
 * Used for content-addressable storage of blobs, Merkle trees, and commits.
 */
std::string sha256(const std::string& data);

/**
 * Computes a Git-style typed object hash: SHA-256("<type> <size>\0<content>").
 * Prefixing with type and byte length ensures a blob, tree, and commit
 * with identical payloads never hash to the same object ID.
 */
std::string hashObject(const std::string& type, const std::string& content);

/**
 * Returns a shortened prefix of a hex hash (default 8 chars) for UI/CLI display.
 */
std::string shortHash(const std::string& hash, std::size_t length = 8);

} // namespace minigit

#endif // MINIGIT_CORE_HASH_HPP
