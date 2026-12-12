#include "core/ObjectStore.hpp"
#include "core/FsUtils.hpp"
#include "core/Hash.hpp"

#include <sstream>
#include <stdexcept>
#include <vector>

namespace minigit {

ObjectStore::ObjectStore(const std::filesystem::path& repoRoot)
    : objectsDir_(repoRoot / ".mygit" / "objects") {}

std::string ObjectStore::writeObject(const std::string& type, const std::string& content) const {
    const std::string hash = hashObject(type, content);
    const std::filesystem::path objPath = objectsDir_ / hash;

    // Content-addressable deduplication: identical content already stored on disk
    if (!FsUtils::isFile(objPath)) {
        std::ostringstream oss;
        oss << "type " << type << "\n"
            << "size " << content.size() << "\n\n"
            << content;
        FsUtils::writeFile(objPath, oss.str());
    }
    return hash;
}

bool ObjectStore::exists(const std::string& hash) const {
    if (hash.empty()) {
        return false;
    }
    return FsUtils::isFile(objectsDir_ / hash);
}

std::string ObjectStore::resolveHash(const std::string& hashOrPrefix) const {
    if (hashOrPrefix.empty()) {
        return "";
    }
    if (FsUtils::isFile(objectsDir_ / hashOrPrefix)) {
        return hashOrPrefix;
    }
    if (!FsUtils::isDirectory(objectsDir_)) {
        return "";
    }

    std::vector<std::string> matches;
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(objectsDir_, ec)) {
        if (!entry.is_regular_file(ec)) {
            continue;
        }
        std::string name = entry.path().filename().string();
        if (name.rfind(hashOrPrefix, 0) == 0) {
            matches.push_back(name);
        }
    }

    if (matches.empty()) {
        return "";
    }
    if (matches.size() > 1) {
        throw std::runtime_error("Ambiguous object hash prefix: " + hashOrPrefix);
    }
    return matches[0];
}

ObjectRecord ObjectStore::readObject(const std::string& hashOrPrefix) const {
    const std::string fullHash = resolveHash(hashOrPrefix);
    if (fullHash.empty()) {
        throw std::runtime_error("Object not found: " + hashOrPrefix);
    }

    const std::string raw = FsUtils::readFile(objectsDir_ / fullHash);
    const std::size_t sep = raw.find("\n\n");
    if (sep == std::string::npos) {
        throw std::runtime_error("Corrupt object file: " + fullHash);
    }

    const std::string header = raw.substr(0, sep);
    const std::string payload = raw.substr(sep + 2);

    ObjectRecord record;
    record.content = payload;

    std::istringstream hss(header);
    std::string line;
    while (std::getline(hss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.rfind("type ", 0) == 0) {
            record.type = line.substr(5);
        }
    }

    if (record.type.empty()) {
        throw std::runtime_error("Missing object type header: " + fullHash);
    }
    return record;
}

} // namespace minigit
