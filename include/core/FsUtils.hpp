#ifndef MINIGIT_CORE_FSUTILS_HPP
#define MINIGIT_CORE_FSUTILS_HPP

#include <filesystem>
#include <string>
#include <vector>

namespace minigit {
namespace fs = std::filesystem;

namespace FsUtils {

bool exists(const fs::path& path);
bool isDirectory(const fs::path& path);
bool isFile(const fs::path& path);

/** Creates `path` and any missing parent directories. */
bool createDirectories(const fs::path& path);

/** Reads the entire file into a string (binary-safe). Throws std::runtime_error on failure. */
std::string readFile(const fs::path& path);

/** Writes `content` to `path`, creating parent directories automatically. */
void writeFile(const fs::path& path, const std::string& content);

/** Removes a file or directory (non-recursive for safety). */
bool removeFile(const fs::path& path);

/** Converts Windows backslashes to forward slashes for portable repo-relative paths. */
std::string normalizePath(const fs::path& path);

/**
 * Recursively lists all regular files under `repoRoot` as sorted, normalized
 * relative paths, skipping `.mygit` and `.git` metadata directories.
 */
std::vector<std::string> listWorkingFiles(const fs::path& repoRoot);

} // namespace FsUtils
} // namespace minigit

#endif // MINIGIT_CORE_FSUTILS_HPP
