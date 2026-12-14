#include "core/FsUtils.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace minigit {
namespace FsUtils {

bool exists(const fs::path& path) {
    std::error_code ec;
    return fs::exists(path, ec);
}

bool isDirectory(const fs::path& path) {
    std::error_code ec;
    return fs::is_directory(path, ec);
}

bool isFile(const fs::path& path) {
    std::error_code ec;
    return fs::is_regular_file(path, ec);
}

bool createDirectories(const fs::path& path) {
    if (path.empty()) {
        return true;
    }
    std::error_code ec;
    if (fs::exists(path, ec)) {
        return fs::is_directory(path, ec);
    }
    return fs::create_directories(path, ec);
}

std::string readFile(const fs::path& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) {
        throw std::runtime_error("Failed to open file for reading: " + path.string());
    }
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

void writeFile(const fs::path& path, const std::string& content) {
    if (path.has_parent_path()) {
        createDirectories(path.parent_path());
    }
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        throw std::runtime_error("Failed to open file for writing: " + path.string());
    }
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    if (!ofs.good()) {
        throw std::runtime_error("Failed while writing file: " + path.string());
    }
}

bool removeFile(const fs::path& path) {
    std::error_code ec;
    return fs::remove(path, ec);
}

std::string normalizePath(const fs::path& path) {
    std::string s = path.lexically_normal().generic_string();
    while (s.size() >= 2 && s[0] == '.' && s[1] == '/') {
        s.erase(0, 2);
    }
    return s;
}

namespace {

bool globMatch(const std::string& pattern, const std::string& text) {
    std::size_t pi = 0;
    std::size_t ti = 0;
    std::size_t starIdx = std::string::npos;
    std::size_t matchIdx = 0;

    while (ti < text.size()) {
        if (pi < pattern.size() && (pattern[pi] == '?' || pattern[pi] == text[ti])) {
            ++pi;
            ++ti;
        } else if (pi < pattern.size() && pattern[pi] == '*') {
            starIdx = pi++;
            matchIdx = ti;
        } else if (starIdx != std::string::npos) {
            pi = starIdx + 1;
            ti = ++matchIdx;
        } else {
            return false;
        }
    }
    while (pi < pattern.size() && pattern[pi] == '*') {
        ++pi;
    }
    return pi == pattern.size();
}

std::vector<std::string> loadIgnorePatterns(const std::filesystem::path& repoRoot) {
    std::vector<std::string> patterns;
    const std::filesystem::path ignorePath = repoRoot / ".minigitignore";
    std::error_code ec;
    if (!std::filesystem::is_regular_file(ignorePath, ec)) {
        return patterns;
    }
    std::ifstream ifs(ignorePath);
    std::string line;
    while (std::getline(ifs, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        std::size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos) continue;
        std::size_t end = line.find_last_not_of(" \t");
        std::string trimmed = line.substr(start, end - start + 1);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        patterns.push_back(trimmed);
    }
    return patterns;
}

bool isIgnoredByPatterns(
    const std::string& relPath,
    const std::string& fileName,
    bool isDir,
    const std::vector<std::string>& patterns
) {
    for (const auto& rawPat : patterns) {
        std::string pat = rawPat;
        bool dirOnly = false;
        if (!pat.empty() && pat.back() == '/') {
            dirOnly = true;
            pat.pop_back();
        }
        if (pat.empty()) continue;

        if (dirOnly) {
            if (isDir && (globMatch(pat, relPath) || globMatch(pat, fileName))) {
                return true;
            }
            if (relPath == pat || relPath.rfind(pat + "/", 0) == 0) {
                return true;
            }
        } else if (pat.find('/') != std::string::npos) {
            if (globMatch(pat, relPath)) {
                return true;
            }
        } else {
            if (globMatch(pat, fileName) || globMatch(pat, relPath)) {
                return true;
            }
        }
    }
    return false;
}

} // namespace

std::vector<std::string> listWorkingFiles(const fs::path& repoRoot) {
    std::vector<std::string> files;
    if (!isDirectory(repoRoot)) {
        return files;
    }

    const auto ignorePatterns = loadIgnorePatterns(repoRoot);

    std::error_code ec;
    fs::recursive_directory_iterator it(
        repoRoot,
        fs::directory_options::skip_permission_denied,
        ec
    );
    fs::recursive_directory_iterator end;

    while (!ec && it != end) {
        const fs::path entryPath = it->path();
        const std::string name = entryPath.filename().string();
        const bool isDir = it->is_directory(ec);

        // Skip internal VCS metadata directories
        if (isDir && (name == ".mygit" || name == ".git")) {
            it.disable_recursion_pending();
            it.increment(ec);
            continue;
        }

        fs::path rel = fs::relative(entryPath, repoRoot, ec);
        if (!ec) {
            std::string normRel = normalizePath(rel);
            if (!ignorePatterns.empty() && isIgnoredByPatterns(normRel, name, isDir, ignorePatterns)) {
                if (isDir) {
                    it.disable_recursion_pending();
                }
                it.increment(ec);
                continue;
            }
            if (it->is_regular_file(ec)) {
                files.push_back(normRel);
            }
        }
        it.increment(ec);
    }

    std::sort(files.begin(), files.end());
    return files;
}

} // namespace FsUtils
} // namespace minigit
