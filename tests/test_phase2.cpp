#include "core/FsUtils.hpp"
#include "core/Hash.hpp"
#include "core/Index.hpp"
#include "core/ObjectStore.hpp"
#include "ds/CommitDAG.hpp"
#include "ds/HashTable.hpp"
#include "ds/MerkleTree.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>

using namespace minigit;

void testHashTable() {
    HashTable<std::string, int> ht(4);
    assert(ht.empty());

    // Insert 100 entries to force multiple dynamic rehashes
    for (int i = 0; i < 100; ++i) {
        ht.insert("key_" + std::to_string(i), i * 10);
    }
    assert(ht.size() == 100);
    assert(ht.bucketCount() >= 128);
    assert(ht.loadFactor() <= 0.75);

    for (int i = 0; i < 100; ++i) {
        int* v = ht.get("key_" + std::to_string(i));
        assert(v != nullptr && *v == i * 10);
    }

    // Update existing key
    ht.insert("key_42", 999);
    assert(ht.size() == 100);
    assert(*ht.get("key_42") == 999);

    // Copy constructor & remove
    HashTable<std::string, int> copyHt = ht;
    assert(copyHt.remove("key_42"));
    assert(!copyHt.contains("key_42"));
    assert(ht.contains("key_42")); // Original unaffected

    std::cout << "[PASS] Custom HashTable (separate chaining + dynamic rehash)\n";
}

void testObjectStoreAndIndex(const std::filesystem::path& tmpRepo) {
    ObjectStore store(tmpRepo);
    std::string h1 = store.writeObject("blob", "hello world");
    std::string h2 = store.writeObject("blob", "hello world");
    assert(h1 == h2); // Content-addressable deduplication

    ObjectRecord rec = store.readObject(shortHash(h1, 10));
    assert(rec.type == "blob");
    assert(rec.content == "hello world");

    Index idx(tmpRepo);
    idx.stage("src\\main.cpp", h1);
    idx.stage("README.md", store.writeObject("blob", "# MiniGit"));
    idx.save();

    Index reloaded(tmpRepo);
    reloaded.load();
    assert(reloaded.size() == 2);
    assert(reloaded.getHash("src/main.cpp") == h1);

    std::cout << "[PASS] ObjectStore (dedup + prefix) & Index (HashTable persistence)\n";
}

void testMerkleTree(const std::filesystem::path& tmpRepo) {
    ObjectStore store(tmpRepo);
    std::string blobA = store.writeObject("blob", "int main() {}");
    std::string blobB = store.writeObject("blob", "// helper");
    std::string blobR = store.writeObject("blob", "# Docs");

    auto tree1 = MerkleTree::buildFromEntries({
        {"src/main.cpp", blobA},
        {"src/util.cpp", blobB},
        {"docs/README.md", blobR}
    });
    std::string rootHash1 = MerkleTree::persist(*tree1, store);

    // Identical entries in different order must produce the exact same Merkle root hash
    auto tree2 = MerkleTree::buildFromEntries({
        {"docs/README.md", blobR},
        {"src/util.cpp", blobB},
        {"src/main.cpp", blobA}
    });
    assert(tree2->hash == rootHash1);

    // Reload from disk and flatten back into HashTable
    auto loaded = MerkleTree::load(rootHash1, store);
    assert(loaded->hash == rootHash1);
    auto flat = MerkleTree::flatten(*loaded);
    assert(flat.size() == 3);
    assert(flat.getOrDefault("src/main.cpp", "") == blobA);
    assert(flat.getOrDefault("docs/README.md", "") == blobR);

    std::cout << "[PASS] N-ary MerkleTree (deterministic hashing, persist, load, flatten)\n";
}

void testCommitDAG(const std::filesystem::path& tmpRepo) {
    ObjectStore store(tmpRepo);
    CommitDAG dag(tmpRepo);

    auto t0 = MerkleTree::buildFromEntries({{"a.txt", store.writeObject("blob", "v0")}});
    std::string tree0 = MerkleTree::persist(*t0, store);

    // Build a diamond / branching DAG:
    //   c0 -> c1 -> c2 (main)
    //           \-> c3 (feature)
    //   c4 = merge(c2, c3)
    std::string c0 = dag.createCommit(tree0, {}, "Initial commit", "2026-12-12 10:00:00");
    std::string c1 = dag.createCommit(tree0, {c0}, "Common base", "2026-12-12 10:01:00");
    std::string c2 = dag.createCommit(tree0, {c1}, "Main work", "2026-12-12 10:02:00");
    std::string c3 = dag.createCommit(tree0, {c1}, "Feature work", "2026-12-12 10:03:00");

    dag.setBranchCommit("main", c2);
    dag.setBranchCommit("feature", c3);
    dag.setHeadBranch("main");

    assert(dag.currentBranch() == "main");
    assert(dag.headCommitHash() == c2);
    assert(dag.isAncestor(c0, c2));
    assert(!dag.isAncestor(c3, c2));
    assert(dag.findLCA(c2, c3) == c1);

    // 2-parent merge commit
    std::string c4 = dag.createCommit(tree0, {c2, c3}, "Merge feature into main", "2026-12-12 10:04:00");
    dag.setBranchCommit("main", c4);

    auto history = dag.historyBFS(c4);
    assert(history.size() == 5);
    assert(history[0].hash == c4);
    assert(history[0].parents.size() == 2);

    std::cout << "[PASS] CommitDAG (refs, BFS history, ancestry, LCA, 2-parent merge)\n";
}

int main() {
    const std::filesystem::path tmpRepo = std::filesystem::temp_directory_path() / "minigit_phase2_test";
    std::error_code ec;
    std::filesystem::remove_all(tmpRepo, ec);
    FsUtils::createDirectories(tmpRepo / ".mygit" / "objects");
    FsUtils::createDirectories(tmpRepo / ".mygit" / "refs" / "heads");

    testHashTable();
    testObjectStoreAndIndex(tmpRepo);
    testMerkleTree(tmpRepo);
    testCommitDAG(tmpRepo);

    std::filesystem::remove_all(tmpRepo, ec);
    std::cout << "\nAll Phase 2 Data Structure tests passed!\n";
    return 0;
}
