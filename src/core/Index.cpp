#include "core/Index.hpp"
#include "core/FsUtils.hpp"

#include <algorithm>
#include <sstream>

namespace minigit {

Index::Index(const std::filesystem::path& repoRoot)
    : indexPath_(repoRoot / ".mygit" / "index") {}

void Index::load() {
    entries_.clear();
    if (!FsUtils::isFile(indexPath_)) {
        return;
    }

    std::string content = FsUtils::readFile(indexPath_);
    std::istringstream iss(content);
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        std::size_t spacePos = line.find(' ');
        if (spacePos == std::string::npos || spacePos + 1 >= line.size()) {
            continue;
        }
        std::string hash = line.substr(0, spacePos);
        std::string path = FsUtils::normalizePath(line.substr(spacePos + 1));
        entries_.insert(path, hash);
    }
}

void Index::save() const {
    auto list = sortedEntries();
    std::ostringstream oss;
    for (const auto& pair : list) {
        oss << pair.second << " " << pair.first << "\n";
    }
    FsUtils::writeFile(indexPath_, oss.str());
}

void Index::stage(const std::string& relativePath, const std::string& blobHash) {
    entries_.insert(FsUtils::normalizePath(relativePath), blobHash);
}

bool Index::unstage(const std::string& relativePath) {
    return entries_.remove(FsUtils::normalizePath(relativePath));
}

bool Index::contains(const std::string& relativePath) const {
    return entries_.contains(FsUtils::normalizePath(relativePath));
}

std::string Index::getHash(const std::string& relativePath) const {
    return entries_.getOrDefault(FsUtils::normalizePath(relativePath), "");
}

void Index::clear() {
    entries_.clear();
}

std::size_t Index::size() const {
    return entries_.size();
}

bool Index::empty() const {
    return entries_.empty();
}

std::vector<std::pair<std::string, std::string>> Index::sortedEntries() const {
    auto list = entries_.entries();
    std::sort(list.begin(), list.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    return list;
}

} // namespace minigit
