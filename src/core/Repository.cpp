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

std::vector<std::string> Repository::listBranches() const {
    requireInitialized();
    return dag_.listBranches();
}

void Repository::createBranch(const std::string& branchName) {
    requireInitialized();
    if (branchName.empty()) {
        throw std::runtime_error("Branch name cannot be empty.");
    }
    if (branchName.find('/') != std::string::npos || branchName.find('\\') != std::string::npos ||
        branchName.find(' ') != std::string::npos) {
        throw std::runtime_error("Invalid branch name: '" + branchName + "'");
    }
    if (dag_.branchExists(branchName)) {
        throw std::runtime_error("Branch already exists: " + branchName);
    }
    const std::string headHash = dag_.headCommitHash();
    if (headHash.empty()) {
        throw std::runtime_error("Cannot create branch before the initial commit.");
    }
    dag_.setBranchCommit(branchName, headHash);
}

MergeResult Repository::merge(const std::string& branchName) {
    requireInitialized();
    if (dag_.isDetachedHead()) {
        throw std::runtime_error("Cannot merge in detached HEAD state. Checkout a branch first.");
    }
    if (!dag_.branchExists(branchName)) {
        throw std::runtime_error("Branch not found: " + branchName);
    }

    const std::string currBranch = dag_.currentBranch();
    if (currBranch == branchName) {
        throw std::runtime_error("Cannot merge branch '" + branchName + "' into itself.");
    }

    const std::string oursHash = dag_.headCommitHash();
    const std::string theirsHash = dag_.getBranchCommit(branchName);
    if (oursHash.empty() || theirsHash.empty()) {
        throw std::runtime_error("Both branches must have at least one commit to merge.");
    }

    MergeResult result;

    // 1. Already up-to-date?
    if (oursHash == theirsHash || dag_.isAncestor(theirsHash, oursHash)) {
        result.kind = MergeKind::AlreadyUpToDate;
        result.lcaHash = theirsHash;
        result.commitHash = oursHash;
        return result;
    }

    // 2. Fast-Forward merge? (ours is a direct ancestor of theirs)
    if (dag_.isAncestor(oursHash, theirsHash)) {
        HashTable<std::string, std::string> targetFiles = loadCommitFiles(theirsHash);
        Index idx(root_);
        idx.load();
        for (const auto& entry : idx.sortedEntries()) {
            if (!targetFiles.contains(entry.first)) {
                FsUtils::removeFile(root_ / entry.first);
            }
        }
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
        dag_.setBranchCommit(currBranch, theirsHash);

        result.kind = MergeKind::FastForward;
        result.lcaHash = oursHash;
        result.commitHash = theirsHash;
        return result;
    }

    // 3. True 3-Way Merge using Lowest Common Ancestor (LCA) on Commit DAG
    const std::string lcaHash = dag_.findLCA(oursHash, theirsHash);
    result.lcaHash = lcaHash;

    HashTable<std::string, std::string> baseFiles = loadCommitFiles(lcaHash);
    HashTable<std::string, std::string> oursFiles = loadCommitFiles(oursHash);
    HashTable<std::string, std::string> theirsFiles = loadCommitFiles(theirsHash);

    // Collect sorted union of all file paths across base, ours, and theirs
    HashTable<std::string, bool> allPathsSet;
    for (const auto& e : baseFiles.entries())   allPathsSet.insert(e.first, true);
    for (const auto& e : oursFiles.entries())   allPathsSet.insert(e.first, true);
    for (const auto& e : theirsFiles.entries()) allPathsSet.insert(e.first, true);

    std::vector<std::string> allPaths = allPathsSet.keys();
    std::sort(allPaths.begin(), allPaths.end());

    // Clear old tracked files that may be deleted by the merge
    Index idx(root_);
    idx.load();
    auto oldTracked = idx.sortedEntries();
    idx.clear();

    HashTable<std::string, std::string> mergedFiles;

    for (const std::string& path : allPaths) {
        const std::string b = baseFiles.getOrDefault(path, "");
        const std::string o = oursFiles.getOrDefault(path, "");
        const std::string t = theirsFiles.getOrDefault(path, "");

        std::string chosenHash;
        if (o == t) {
            chosenHash = o; // Identical on both sides (or both deleted)
        } else if (o == b) {
            chosenHash = t; // Only theirs changed/added/deleted
        } else if (t == b) {
            chosenHash = o; // Only ours changed/added/deleted
        } else {
            // Both sides modified the same file differently -> emit conflict markers
            std::string oursContent = o.empty() ? "" : store_.readObject(o).content;
            std::string theirsContent = t.empty() ? "" : store_.readObject(t).content;
            std::string mergedContent =
                "<<<<<<< HEAD (" + currBranch + ")\n" +
                oursContent +
                ((!oursContent.empty() && oursContent.back() != '\n') ? "\n" : "") +
                "=======\n" +
                theirsContent +
                ((!theirsContent.empty() && theirsContent.back() != '\n') ? "\n" : "") +
                ">>>>>>> " + branchName + "\n";

            chosenHash = store_.writeObject("blob", mergedContent);
            result.conflicts.push_back(path);
        }

        if (!chosenHash.empty()) {
            mergedFiles.insert(path, chosenHash);
        }
    }

    // Remove previously tracked files absent from the merged result
    for (const auto& oldEntry : oldTracked) {
        if (!mergedFiles.contains(oldEntry.first)) {
            FsUtils::removeFile(root_ / oldEntry.first);
        }
    }

    // Write merged snapshot to disk and staging index
    auto mergedList = mergedFiles.entries();
    std::sort(mergedList.begin(), mergedList.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    for (const auto& entry : mergedList) {
        ObjectRecord blob = store_.readObject(entry.second);
        FsUtils::writeFile(root_ / entry.first, blob.content);
        idx.stage(entry.first, entry.second);
    }
    idx.save();

    // Persist Merkle Tree and create a 2-parent merge commit in the Commit DAG
    auto mergedTree = MerkleTree::buildFromEntries(idx.sortedEntries());
    std::string mergedTreeHash = MerkleTree::persist(*mergedTree, store_);

    std::string mergeMsg = "Merge branch '" + branchName + "' into " + currBranch;
    if (!result.conflicts.empty()) {
        mergeMsg += " (with conflicts)";
    }
    std::string mergeCommitHash = dag_.createCommit(mergedTreeHash, {oursHash, theirsHash}, mergeMsg);
    dag_.setBranchCommit(currBranch, mergeCommitHash);

    result.kind = result.conflicts.empty() ? MergeKind::ThreeWayClean : MergeKind::ThreeWayConflict;
    result.commitHash = mergeCommitHash;
    return result;
}

std::vector<FileDiff> Repository::diffWorking(const std::string& fileFilter) const {
    requireInitialized();
    const std::string normFilter = fileFilter.empty() ? "" : FsUtils::normalizePath(fileFilter);

    Index idx(root_);
    idx.load();

    std::vector<FileDiff> diffs;
    for (const auto& entry : idx.sortedEntries()) {
        const std::string& path = entry.first;
        if (!normFilter.empty() && path != normFilter) {
            continue;
        }
        std::string oldText = store_.readObject(entry.second).content;
        std::string newText = FsUtils::isFile(root_ / path) ? FsUtils::readFile(root_ / path) : "";
        if (oldText != newText) {
            diffs.push_back(Diff::compute(path, oldText, newText));
        }
    }
    return diffs;
}

std::vector<FileDiff> Repository::diffCommits(
    const std::string& refA,
    const std::string& refB,
    const std::string& fileFilter
) const {
    requireInitialized();
    const std::string hashA = dag_.resolveRef(refA);
    const std::string hashB = dag_.resolveRef(refB);
    if (hashA.empty()) throw std::runtime_error("Unknown ref: " + refA);
    if (hashB.empty()) throw std::runtime_error("Unknown ref: " + refB);

    const std::string normFilter = fileFilter.empty() ? "" : FsUtils::normalizePath(fileFilter);

    auto filesA = loadCommitFiles(hashA);
    auto filesB = loadCommitFiles(hashB);

    HashTable<std::string, bool> allPaths;
    for (const auto& e : filesA.entries()) allPaths.insert(e.first, true);
    for (const auto& e : filesB.entries()) allPaths.insert(e.first, true);

    auto sortedPaths = allPaths.keys();
    std::sort(sortedPaths.begin(), sortedPaths.end());

    std::vector<FileDiff> diffs;
    for (const std::string& path : sortedPaths) {
        if (!normFilter.empty() && path != normFilter) {
            continue;
        }
        std::string hA = filesA.getOrDefault(path, "");
        std::string hB = filesB.getOrDefault(path, "");
        if (hA == hB) {
            continue; // O(1) hash skip when file is identical!
        }
        std::string textA = hA.empty() ? "" : store_.readObject(hA).content;
        std::string textB = hB.empty() ? "" : store_.readObject(hB).content;
        diffs.push_back(Diff::compute(path, textA, textB));
    }
    return diffs;
}

} // namespace minigit
