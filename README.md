# MiniGit — Data Structures Version Control System (C++17 + Raylib GUI)

A simplified, Git-like Version Control System built from scratch in **C++17** for a Data Structures course project. MiniGit ships with **both** a fast Command-Line Interface (`minigit.exe`) and an interactive dark-themed **Raylib Desktop GUI** (`minigit_gui.exe` — *MiniGit Studio*) powered by the exact same core engine.

---

## Core Data Structures & Algorithms Showcased

| Component | Data Structure / Algorithm | Location | Time Complexity |
| :--- | :--- | :--- | :--- |
| Staging Index & Object Cache | **Custom Hash Table** (Separate Chaining + Dynamic Rehashing + 64-bit FNV-1a) | `include/ds/HashTable.hpp` | $O(1)$ average insert / lookup / delete |
| Directory Snapshots & Dedup | **N-ary Merkle Tree** (Bottom-up SHA-256 hashing) | `include/ds/MerkleTree.hpp`, `src/core/MerkleTree.cpp` | $O(N)$ build, $O(1)$ subtree equality check |
| Commit History (`log`) | **Commit DAG** + Breadth-First Search (BFS) | `include/ds/CommitDAG.hpp`, `src/core/CommitDAG.cpp` | $O(V + E)$ |
| 3-Way Merge Base (`merge`) | **Commit DAG Lowest Common Ancestor (LCA)** via BFS distance intersection | `CommitDAG::findLCA()` | $O(V + E)$ |
| File Comparison (`diff`) | **Dynamic Programming — Longest Common Subsequence (LCS)** | `include/core/Diff.hpp`, `src/core/Diff.cpp` | $O(m \cdot n)$ for $m, n$ lines |
| Content Addressing | **SHA-256** (zero external dependencies) with typed headers | `include/core/Hash.hpp`, `src/core/Hash.cpp` | $O(L)$ for $L$ bytes |

---

## Storage Layout (`.mygit/`)
Plain-text serialization for easy inspection and course viva demonstrations:
```text
.mygit/
├── HEAD              # Symbolic branch ref ("ref: refs/heads/main") or detached commit hash
├── index             # Staging area ("<blobHash> <relativePath>" sorted lines)
├── refs/heads/       # One file per branch storing its tip commit hash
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
.\minigit.exe log
```

### Raylib Desktop GUI (`minigit_gui.exe`)
Run `.\minigit_gui.exe` (or double-click it):
- Click **`Demo Repo`** in the top bar to instantly generate a branching sample repository with a live unstaged edit.
- **Left Sidebar:** View Staged / Modified / Untracked files, click any modified file for its **LCS Diff**, stage files with `+` or `Stage All`, and commit.
- **Center Canvas:** Drag to pan, scroll to zoom, click any commit node in the **Commit DAG**.
- **Right Panel:** Inspect commit metadata, **Checkout** any commit, create/switch branches, and click **Merge** to watch the **LCA node highlight in amber** on the DAG!
- **Bottom Inspector:** Switch between **LCS Diff Viewer** and **Merkle Tree Hash Inspector**.

---

## Running Automated Tests
```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tests\test_minigit.ps1
```
