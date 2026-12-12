#include "core/Repository.hpp"
#include "core/FsUtils.hpp"
#include "core/Hash.hpp"

#include <algorithm>
#include <stdexcept>

namespace minigit {

Repository::Repository(const std::filesystem::path& root)
    : root_(std::filesystem::absolute(root)), store_(root_), dag_(root_) {}

bool Repository::isInitialized() const {
    return FsUtils::isDirectory(root_ / ".mygit") &&
           FsUtils::isFile(root_ / ".mygit" / "HEAD");
}

void Repository::requireInitialized() const {
    if (!isInitialized()) {
        throw std::runtime_error("Not a MiniGit repository (missing .mygit). Run 'minigit init' first.");
    }
}

HashTable<std::string, std::string> Repository::loadCommitFiles(const std::string& commitHash) const {
    if (commitHash.empty()) {
        return HashTable<std::string, std::string>{};
    }
    Commit c = dag_.getCommit(commitHash);
    if (c.treeHash.empty()) {
        return HashTable<std::string, std::string>{};
    }
    auto tree = MerkleTree::load(c.treeHash, store_);
    return MerkleTree::flatten(*tree);
}

void Repository::init() {
    if (isInitialized()) {
        throw std::runtime_error("MiniGit repository already initialized in " + root_.string());
    }
    FsUtils::createDirectories(root_ / ".mygit" / "objects");
    FsUtils::createDirectories(root_ / ".mygit" / "refs" / "heads");
    dag_.setHeadBranch("main");

    Index idx(root_);
    idx.save();
}

std::vector<std::string> Repository::add(const std::string& pathArg) {
    requireInitialized();

    Index idx(root_);
    idx.load();

    std::vector<std::string> staged;

    if (pathArg == "." || pathArg == "./" || pathArg == ".\\") {
        // Stage all existing working files
        auto workFiles = FsUtils::listWorkingFiles(root_);
        HashTable<std::string, bool> presentOnDisk;
        for (const std::string& rel : workFiles) {
            presentOnDisk.insert(rel, true);
            std::string content = FsUtils::readFile(root_ / rel);
            std::string blobHash = store_.writeObject("blob", content);
            idx.stage(rel, blobHash);
            staged.push_back(rel);
        }
        // Unstage files that were deleted from disk
        for (const auto& entry : idx.sortedEntries()) {
            if (!presentOnDisk.contains(entry.first)) {
                idx.unstage(entry.first);
                staged.push_back(entry.first + " (deleted)");
            }
        }
    } else {
        std::filesystem::path targetPath = std::filesystem::path(pathArg);
        if (targetPath.is_relative()) {
            targetPath = root_ / targetPath;
        }
        std::error_code ec;
        std::filesystem::path relPath = std::filesystem::relative(targetPath, root_, ec);
        if (ec) {
            throw std::runtime_error("Path is outside repository: " + pathArg);
        }
        std::string normRel = FsUtils::normalizePath(relPath);

        if (FsUtils::isDirectory(targetPath)) {
            auto allFiles = FsUtils::listWorkingFiles(root_);
            std::string dirPrefix = normRel.empty() ? "" : (normRel + "/");
            for (const std::string& rel : allFiles) {
                if (dirPrefix.empty() || rel.rfind(dirPrefix, 0) == 0) {
                    std::string content = FsUtils::readFile(root_ / rel);
                    std::string blobHash = store_.writeObject("blob", content);
                    idx.stage(rel, blobHash);
                    staged.push_back(rel);
                }
            }
        } else if (FsUtils::isFile(targetPath)) {
            std::string content = FsUtils::readFile(targetPath);
            std::string blobHash = store_.writeObject("blob", content);
            idx.stage(normRel, blobHash);
            staged.push_back(normRel);
        } else if (idx.contains(normRel)) {
            // File was deleted on disk -> stage its deletion by removing from index
            idx.unstage(normRel);
            staged.push_back(normRel + " (deleted)");
        } else {
            throw std::runtime_error("Path does not exist: " + pathArg);
        }
    }

    idx.save();
    return staged;
}

std::string Repository::commit(const std::string& message) {
    requireInitialized();
    if (message.empty()) {
        throw std::runtime_error("Commit message cannot be empty.");
    }

    Index idx(root_);
    idx.load();

    auto entries = idx.sortedEntries();
    const std::string parentHash = dag_.headCommitHash();

    if (parentHash.empty() && entries.empty()) {
        throw std::runtime_error("Nothing to commit (staging area is empty). Use 'minigit add <file>' first.");
    }

    // Build N-ary Merkle Tree from the staging index
    auto treeRoot = MerkleTree::buildFromEntries(entries);

    // Prevent no-op commits when the Merkle root hash is identical to HEAD's tree
    if (!parentHash.empty()) {
        Commit headCommit = dag_.getCommit(parentHash);
        if (headCommit.treeHash == treeRoot->hash) {
            throw std::runtime_error("Nothing to commit (staged snapshot is identical to HEAD).");
        }
    }

    const std::string treeHash = MerkleTree::persist(*treeRoot, store_);

    std::vector<std::string> parents;
    if (!parentHash.empty()) {
        parents.push_back(parentHash);
    }

    const std::string newCommitHash = dag_.createCommit(treeHash, parents, message);

    if (dag_.isDetachedHead()) {
        dag_.setHeadDetached(newCommitHash);
    } else {
        std::string branch = dag_.currentBranch();
        if (branch.empty()) {
            branch = "main";
            dag_.setHeadBranch(branch);
        }
        dag_.setBranchCommit(branch, newCommitHash);
    }

    return newCommitHash;
}

StatusReport Repository::status() const {
    requireInitialized();

    StatusReport report;
    report.headHash = dag_.headCommitHash();
    report.branch = dag_.isDetachedHead() ? "(detached HEAD)" : dag_.currentBranch();
    if (report.branch.empty()) {
        report.branch = "main";
    }

    // 1. Load HEAD commit files (from Merkle Tree)
    HashTable<std::string, std::string> headFiles = loadCommitFiles(report.headHash);

    // 2. Load Staging Index (from custom HashTable)
    Index idx(root_);
    idx.load();
    const auto& indexTable = idx.table();

    // 3. Scan Working Directory on disk
    auto workFilesList = FsUtils::listWorkingFiles(root_);
    HashTable<std::string, std::string> workFiles;
    for (const std::string& rel : workFilesList) {
        std::string content = FsUtils::readFile(root_ / rel);
        workFiles.insert(rel, hashObject("blob", content));
    }

    // Compare Index vs HEAD -> Staged changes
    for (const auto& entry : idx.sortedEntries()) {
        const std::string& path = entry.first;
        const std::string& idxHash = entry.second;
        const std::string* headHash = headFiles.get(path);
        if (headHash == nullptr) {
            report.stagedNew.push_back(path);
        } else if (*headHash != idxHash) {
            report.stagedModified.push_back(path);
        }
    }
    for (const auto& entry : headFiles.entries()) {
        if (!indexTable.contains(entry.first)) {
            report.stagedDeleted.push_back(entry.first);
        }
    }

    // Compare Working Tree vs Index -> Unstaged changes & Untracked files
    for (const auto& entry : idx.sortedEntries()) {
        const std::string& path = entry.first;
        const std::string& idxHash = entry.second;
        const std::string* diskHash = workFiles.get(path);
        if (diskHash == nullptr) {
            report.deletedNotStaged.push_back(path);
        } else if (*diskHash != idxHash) {
            report.modifiedNotStaged.push_back(path);
        }
    }
    for (const std::string& rel : workFilesList) {
        if (!indexTable.contains(rel)) {
            report.untracked.push_back(rel);
        }
    }

    std::sort(report.stagedDeleted.begin(), report.stagedDeleted.end());
    return report;
}

std::vector<Commit> Repository::log(std::size_t maxCount) const {
    requireInitialized();
    const std::string headHash = dag_.headCommitHash();
    if (headHash.empty()) {
        return {};
    }
    auto history = dag_.historyBFS(headHash);
    if (maxCount > 0 && history.size() > maxCount) {
        history.resize(maxCount);
    }
    return history;
}

std::string Repository::checkout(const std::string& target) {
    requireInitialized();
    if (target.empty()) {
        throw std::runtime_error("Checkout target cannot be empty.");
    }

    const bool isBranch = dag_.branchExists(target);
    const std::string targetHash = dag_.resolveRef(target);
    if (targetHash.empty()) {
        throw std::runtime_error("Unknown branch or commit: " + target);
    }

    // Load target snapshot from its Merkle Tree
    HashTable<std::string, std::string> targetFiles = loadCommitFiles(targetHash);

    // Load current index so we remove previously-tracked files not present in target
    Index idx(root_);
    idx.load();
    for (const auto& entry : idx.sortedEntries()) {
        if (!targetFiles.contains(entry.first)) {
            FsUtils::removeFile(root_ / entry.first);
        }
    }

    // Restore every file from the target commit's Merkle Tree into the working directory
    idx.clear();
    auto targetList = targetFiles.entries();
    std::sort(targetList.begin(), targetList.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });

    for (const auto& entry : targetList) {
        ObjectRecord blob = store_.readObject(entry.second);
        FsUtils::writeFile(root_ / entry.first, blob.content);
        idx.stage(entry.first, entry.second);
    }
    idx.save();

    if (isBranch) {
        dag_.setHeadBranch(target);
    } else {
        dag_.setHeadDetached(targetHash);
    }

    return targetHash;
}

} // namespace minigit
