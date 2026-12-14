# MiniGit — Visual & CLI Version Control System in C++17

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![GUI](https://img.shields.io/badge/GUI-Raylib%20Studio-2563EB?style=flat-square)
![Platform](https://img.shields.io/badge/Platform-Windows-0EA5E9?style=flat-square)
![Zero Dependencies](https://img.shields.io/badge/Core-Zero%20External%20Deps-10B981?style=flat-square)

**MiniGit** is a Git-inspired Version Control System engineered from scratch in **C++17** with zero external core dependencies. Designed to make Git's internals tangible and inspectable, MiniGit pairs a full-featured **Command-Line Interface** (`minigit.exe`) with **MiniGit Studio** (`minigit_gui.exe`) — a dark-themed, interactive **Raylib Desktop GUI** that visualizes the Commit DAG, Lowest Common Ancestor (LCA) 3-way merges, Dynamic Programming LCS diffs, and SHA-256 Merkle Trees in real time.

---

## Screenshots — MiniGit Studio

### 1. Interactive Commit DAG & Live LCS Diff Viewer
Browse working-tree modifications, stage files individually or in bulk, explore the branching Commit DAG, and inspect line-by-line additions and deletions computed with Dynamic Programming LCS.

![MiniGit Studio Overview — Commit DAG and LCS Diff Viewer](docs/screenshots/minigit-studio-overview.png)

### 2. Merkle Tree Snapshot Inspector
Inspect any commit's hierarchical directory snapshot (`DIR` and `BLOB` nodes) alongside bottom-up **SHA-256** content hashes for instant deduplication and integrity verification.

![MiniGit Studio — Merkle Tree Hash Inspector](docs/screenshots/minigit-studio-merkle.png)

### 3. 3-Way Merge with LCA Highlighting
Perform a 3-way merge between divergent branches directly from the GUI and watch the **Lowest Common Ancestor (LCA)** node highlight in amber on the Commit DAG while the merged Merkle tree updates automatically.

![MiniGit Studio — 3-Way Merge and Amber LCA Highlight](docs/screenshots/minigit-studio-merge-lca.png)

---

## Key Features

- **Content-Addressable Object Store (`.mygit/objects/`):** Pure C++17 SHA-256 hashing with typed object headers (`blob`, `tree`, `commit`) and plain-text serialization for easy inspection.
- **Branching, Tags, Checkout & Detached HEAD:** Create, list, and switch branches, create lightweight tags (`.mygit/refs/tags/`), or check out any historical commit snapshot safely.
- **Working-Tree Stash Stack (`stash` / `stash pop`):** Save and restore uncommitted changes using a custom $O(1)$ singly-linked `Stack<T>` persisted in `.mygit/stash`.
- **`.minigitignore` Filtering:** Glob and directory pattern matching (`*.log`, `build/`, etc.) integrated directly into working-tree traversal.
- **3-Way Merge Engine with Conflict Detection:** Automatically detects fast-forward, already-up-to-date, and true 3-way merges using BFS-based Lowest Common Ancestor (LCA) resolution, writing standard conflict markers when edits collide.
- **Dual Interface (CLI + Desktop GUI):** Both `minigit.exe` and `minigit_gui.exe` share the exact same `Repository` core engine.
- **One-Click Demo Sandbox:** Launch `minigit_gui.exe` and click **`Demo Repo`** to spin up a branching sample repository with a live unstaged edit ready to diff and merge.

---

## Core Data Structures & Algorithms

| Component | Data Structure / Algorithm | Location | Time Complexity |
| :--- | :--- | :--- | :--- |
| Staging Index & Object Cache | **Custom Hash Table** (Separate Chaining + Dynamic Rehashing + 64-bit FNV-1a) | `include/ds/HashTable.hpp` | $O(1)$ average insert / lookup / delete |
| Directory Snapshots & Dedup | **N-ary Merkle Tree** (Bottom-up SHA-256 hashing) | `include/ds/MerkleTree.hpp`, `src/core/MerkleTree.cpp` | $O(N)$ build, $O(1)$ subtree equality check |
| Commit History (`log`) | **Commit DAG** + Breadth-First Search (BFS) | `include/ds/CommitDAG.hpp`, `src/core/CommitDAG.cpp` | $O(V + E)$ |
| 3-Way Merge Base (`merge`) | **Commit DAG Lowest Common Ancestor (LCA)** via BFS distance intersection | `CommitDAG::findLCA()` | $O(V + E)$ |
| File Comparison (`diff`) | **Dynamic Programming — Longest Common Subsequence (LCS)** | `include/core/Diff.hpp`, `src/core/Diff.cpp` | $O(m \cdot n)$ for $m, n$ lines |
| Content Addressing | **SHA-256** (zero external dependencies) with typed headers | `include/core/Hash.hpp`, `src/core/Hash.cpp` | $O(L)$ for $L$ bytes |
| Working-Tree Stash (`stash`) | **Custom Singly-Linked LIFO Stack** | `include/ds/Stack.hpp`, `src/core/Repository.cpp` | $O(1)$ push / pop / top |

---

## Storage Layout (`.mygit/`)

Plain-text serialization keeps repository internals transparent for debugging and demonstrations:

```text
.mygit/
├── HEAD              # Symbolic branch ref ("ref: refs/heads/main") or detached commit hash
├── index             # Staging area ("<blobHash> <relativePath>" sorted lines)
├── refs/heads/       # One file per branch storing its tip commit hash
├── refs/tags/        # Lightweight tags pointing to commit hashes
├── stash             # LIFO stash stack snapshots (Merkle tree hashes + metadata)
└── objects/          # Content-addressable blobs, Merkle trees, and commits by SHA-256 hash
```

---

## Building & Running (Windows — w64devkit GCC 15.2.0 + Raylib)

Compiles directly from `.cpp` source files (zero intermediate `.o` files):

```powershell
# Build both CLI and Raylib GUI
C:\raylib\w64devkit\bin\mingw32-make.exe all

# Or build individually
C:\raylib\w64devkit\bin\mingw32-make.exe cli   # -> minigit.exe
C:\raylib\w64devkit\bin\mingw32-make.exe gui   # -> minigit_gui.exe
```

### CLI Quick Start (`minigit.exe`)

```powershell
.\minigit.exe init
.\minigit.exe add .
.\minigit.exe commit -m "Initial commit"
.\minigit.exe status
.\minigit.exe branch feature
.\minigit.exe checkout feature
.\minigit.exe diff
.\minigit.exe checkout main
.\minigit.exe merge feature
.\minigit.exe tag v1.0
.\minigit.exe stash "WIP experiment"
.\minigit.exe stash pop
.\minigit.exe log
```

### Raylib Desktop GUI (`minigit_gui.exe`)

Run `.\minigit_gui.exe` (or pass a folder path: `.\minigit_gui.exe C:\path\to\repo`):

- Click **`Demo Repo`** in the top bar to generate a branching sample repository with a `v1.0` tag and a live unstaged edit, or **drag and drop** any folder onto the window to open it.
- **Top Bar:** Switch between **GitHub Dark** and **Daylight Light** themes with the **`Light` / `Dark`** button.
- **Left Sidebar:** View Staged / Modified / Untracked files (respecting `.minigitignore`), click any modified file for its **LCS Diff**, **Stash / Pop** uncommitted changes, stage files with `+` or `Stage All`, and commit.
- **Center Canvas:** Drag to pan, scroll to zoom, use the live **Search** bar to highlight commits by hash, message, branch, or gold `tag:` badge, and click any commit node in the **Commit DAG**.
- **Right Panel:** Inspect commit metadata, **Checkout** any commit, create lightweight **Tags**, create/switch branches, and click **Merge** to watch the **LCA node highlight in amber** on the DAG.
- **Bottom Inspector:** Switch between **LCS Diff Viewer** and **Merkle Tree Inspector**.

---

## Running Automated Tests

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tests\test_minigit.ps1
```
