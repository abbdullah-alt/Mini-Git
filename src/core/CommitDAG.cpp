#include "ds/CommitDAG.hpp"
#include "core/FsUtils.hpp"

#include <algorithm>
#include <ctime>
#include <iomanip>
#include <limits>
#include <queue>
#include <sstream>
#include <stdexcept>

namespace minigit {
namespace {

std::string trimWhitespace(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    return s.substr(start, end - start);
}

} // namespace

CommitDAG::CommitDAG(const std::filesystem::path& repoRoot)
    : repoRoot_(repoRoot), store_(repoRoot) {}

std::filesystem::path CommitDAG::headPath() const {
    return repoRoot_ / ".mygit" / "HEAD";
}

std::filesystem::path CommitDAG::refsHeadsDir() const {
    return repoRoot_ / ".mygit" / "refs" / "heads";
}

std::string CommitDAG::currentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &now);
#else
    localtime_r(&now, &tmBuf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string CommitDAG::serializeCommit(const Commit& commit) {
    std::ostringstream oss;
    oss << "tree " << commit.treeHash << "\n";
    for (const std::string& p : commit.parents) {
        if (!p.empty()) {
            oss << "parent " << p << "\n";
        }
    }
    oss << "timestamp " << commit.timestamp << "\n\n";
    oss << commit.message;
    return oss.str();
}

Commit CommitDAG::parseCommit(const std::string& hash, const std::string& rawContent) {
    Commit c;
    c.hash = hash;

    const std::size_t sep = rawContent.find("\n\n");
    const std::string header = (sep == std::string::npos) ? rawContent : rawContent.substr(0, sep);
    c.message = (sep == std::string::npos) ? "" : rawContent.substr(sep + 2);

    std::istringstream iss(header);
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.rfind("tree ", 0) == 0) {
            c.treeHash = line.substr(5);
        } else if (line.rfind("parent ", 0) == 0) {
            c.parents.push_back(line.substr(7));
        } else if (line.rfind("timestamp ", 0) == 0) {
            c.timestamp = line.substr(10);
        }
    }
    return c;
}

std::string CommitDAG::createCommit(
    const std::string& treeHash,
    const std::vector<std::string>& parents,
    const std::string& message,
    const std::string& timestampOverride
) {
    Commit c;
    c.treeHash = treeHash;
    c.parents = parents;
    c.timestamp = timestampOverride.empty() ? currentTimestamp() : timestampOverride;
    c.message = message;

    const std::string serialized = serializeCommit(c);
    c.hash = store_.writeObject("commit", serialized);
    cache_.insert(c.hash, c);
    return c.hash;
}

Commit CommitDAG::getCommit(const std::string& hashOrPrefix) const {
    if (const Commit* cached = cache_.get(hashOrPrefix)) {
        return *cached;
    }

    const std::string fullHash = store_.resolveHash(hashOrPrefix);
    if (fullHash.empty()) {
        throw std::runtime_error("Commit not found: " + hashOrPrefix);
    }

    if (const Commit* cached = cache_.get(fullHash)) {
        return *cached;
    }

    ObjectRecord rec = store_.readObject(fullHash);
    if (rec.type != "commit") {
        throw std::runtime_error("Object is not a commit: " + fullHash);
    }

    Commit c = parseCommit(fullHash, rec.content);
    cache_.insert(fullHash, c);
    return c;
}

std::string CommitDAG::readHeadRaw() const {
    if (!FsUtils::isFile(headPath())) {
        return "";
    }
    return trimWhitespace(FsUtils::readFile(headPath()));
}

bool CommitDAG::isDetachedHead() const {
    const std::string raw = readHeadRaw();
    return !raw.empty() && raw.rfind("ref: ", 0) != 0;
}

std::string CommitDAG::currentBranch() const {
    const std::string raw = readHeadRaw();
    const std::string prefix = "ref: refs/heads/";
    if (raw.rfind(prefix, 0) == 0) {
        return raw.substr(prefix.size());
    }
    return "";
}

std::string CommitDAG::headCommitHash() const {
    const std::string raw = readHeadRaw();
    if (raw.empty()) {
        return "";
    }
    const std::string prefix = "ref: refs/heads/";
    if (raw.rfind(prefix, 0) == 0) {
        return getBranchCommit(raw.substr(prefix.size()));
    }
    return raw;
}

void CommitDAG::setHeadBranch(const std::string& branchName) const {
    FsUtils::writeFile(headPath(), "ref: refs/heads/" + branchName + "\n");
}

void CommitDAG::setHeadDetached(const std::string& commitHash) const {
    FsUtils::writeFile(headPath(), commitHash + "\n");
}

bool CommitDAG::branchExists(const std::string& branchName) const {
    if (branchName.empty()) {
        return false;
    }
    return FsUtils::isFile(refsHeadsDir() / branchName);
}

std::string CommitDAG::getBranchCommit(const std::string& branchName) const {
    const auto path = refsHeadsDir() / branchName;
    if (!FsUtils::isFile(path)) {
        return "";
    }
    return trimWhitespace(FsUtils::readFile(path));
}

void CommitDAG::setBranchCommit(const std::string& branchName, const std::string& commitHash) const {
    FsUtils::writeFile(refsHeadsDir() / branchName, commitHash + "\n");
}

std::vector<std::string> CommitDAG::listBranches() const {
    std::vector<std::string> branches;
    if (!FsUtils::isDirectory(refsHeadsDir())) {
        return branches;
    }
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(refsHeadsDir(), ec)) {
        if (entry.is_regular_file(ec)) {
            branches.push_back(entry.path().filename().string());
        }
    }
    std::sort(branches.begin(), branches.end());
    return branches;
}

std::string CommitDAG::resolveRef(const std::string& refOrHash) const {
    if (refOrHash.empty()) {
        return "";
    }
    if (refOrHash == "HEAD") {
        return headCommitHash();
    }
    if (branchExists(refOrHash)) {
        return getBranchCommit(refOrHash);
    }
    return store_.resolveHash(refOrHash);
}

std::vector<Commit> CommitDAG::historyBFS(const std::string& startHash) const {
    std::vector<Commit> result;
    if (startHash.empty()) {
        return result;
    }

    const std::string fullStart = store_.resolveHash(startHash);
    if (fullStart.empty()) {
        return result;
    }

    HashTable<std::string, bool> visited;
    std::queue<std::string> q;
    visited.insert(fullStart, true);
    q.push(fullStart);

    while (!q.empty()) {
        std::string currHash = q.front();
        q.pop();

        Commit c = getCommit(currHash);
        result.push_back(c);

        for (const std::string& parentHash : c.parents) {
            if (!parentHash.empty() && !visited.contains(parentHash)) {
                visited.insert(parentHash, true);
                q.push(parentHash);
            }
        }
    }
    return result;
}

HashTable<std::string, int> CommitDAG::ancestorsWithDistance(const std::string& startHash) const {
    HashTable<std::string, int> dist;
    if (startHash.empty()) {
        return dist;
    }

    const std::string fullStart = store_.resolveHash(startHash);
    if (fullStart.empty()) {
        return dist;
    }

    std::queue<std::pair<std::string, int>> q;
    dist.insert(fullStart, 0);
    q.push({fullStart, 0});

    while (!q.empty()) {
        auto [currHash, d] = q.front();
        q.pop();

        Commit c = getCommit(currHash);
        for (const std::string& parentHash : c.parents) {
            if (!parentHash.empty() && !dist.contains(parentHash)) {
                dist.insert(parentHash, d + 1);
                q.push({parentHash, d + 1});
            }
        }
    }
    return dist;
}

bool CommitDAG::isAncestor(const std::string& candidateAncestor, const std::string& descendant) const {
    if (candidateAncestor.empty() || descendant.empty()) {
        return false;
    }
    const std::string fullCandidate = store_.resolveHash(candidateAncestor);
    if (fullCandidate.empty()) {
        return false;
    }
    auto ancestors = ancestorsWithDistance(descendant);
    return ancestors.contains(fullCandidate);
}

std::string CommitDAG::findLCA(const std::string& commitA, const std::string& commitB) const {
    auto distA = ancestorsWithDistance(commitA);
    auto distB = ancestorsWithDistance(commitB);

    std::string bestHash;
    int bestScore = std::numeric_limits<int>::max();

    for (const auto& entry : distA.entries()) {
        const int* dB = distB.get(entry.first);
        if (dB != nullptr) {
            int combined = entry.second + *dB;
            if (combined < bestScore) {
                bestScore = combined;
                bestHash = entry.first;
            }
        }
    }
    return bestHash;
}

std::vector<Commit> CommitDAG::allReachableCommits() const {
    HashTable<std::string, bool> visited;
    std::vector<Commit> all;
    std::queue<std::string> q;

    auto enqueueIfValid = [&](const std::string& hash) {
        if (!hash.empty() && !visited.contains(hash)) {
            visited.insert(hash, true);
            q.push(hash);
        }
    };

    enqueueIfValid(headCommitHash());
    for (const std::string& branch : listBranches()) {
        enqueueIfValid(getBranchCommit(branch));
    }

    while (!q.empty()) {
        std::string currHash = q.front();
        q.pop();

        Commit c = getCommit(currHash);
        all.push_back(c);

        for (const std::string& parentHash : c.parents) {
            enqueueIfValid(parentHash);
        }
    }
    return all;
}

} // namespace minigit
