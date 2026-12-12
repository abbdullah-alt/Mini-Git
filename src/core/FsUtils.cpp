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

std::vector<std::string> listWorkingFiles(const fs::path& repoRoot) {
    std::vector<std::string> files;
    if (!isDirectory(repoRoot)) {
        return files;
    }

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

        // Skip internal VCS metadata directories
        if (it->is_directory(ec) && (name == ".mygit" || name == ".git")) {
            it.disable_recursion_pending();
            it.increment(ec);
            continue;
        }

        if (it->is_regular_file(ec)) {
            fs::path rel = fs::relative(entryPath, repoRoot, ec);
            if (!ec) {
                files.push_back(normalizePath(rel));
            }
        }
        it.increment(ec);
    }

    std::sort(files.begin(), files.end());
    return files;
}

} // namespace FsUtils
} // namespace minigit
