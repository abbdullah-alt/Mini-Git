# MiniGit — Step-by-Step Phase Plan

A Data Structures course project: a **Mini-Git Version Control System** in **C++17** with both a **CLI (`minigit.exe`)** and an interactive **Raylib Desktop GUI (`minigit_gui.exe`)**.

---

## Toolchain & Environment
- **Compiler:** `C:\raylib\w64devkit\bin\g++.exe` (GCC 15.2.0, C++17 with `<filesystem>`)
- **Build Tool:** `C:\raylib\w64devkit\bin\mingw32-make.exe` (or `make`)
- **GUI Library:** Raylib (`C:\raylib\raylib\src\raylib.h` & `libraylib.a`)
- **Storage Layout:** Plain-text `.mygit/` directory for easy inspection and debugging

---

## Target Project Architecture

```text
MiniGit/
├── Makefile                 # Builds both minigit.exe (CLI) and minigit_gui.exe (Raylib GUI)
├── include/
│   ├── ds/
│   │   ├── HashTable.hpp    # Custom Hash Table (separate chaining + dynamic resizing)
│   │   ├── MerkleTree.hpp   # N-ary / Merkle Tree for directory snapshots
│   │   └── CommitDAG.hpp    # Directed Acyclic Graph for commits, traversals & LCA
│   ├── core/
│   │   ├── Hash.hpp         # Content hashing (SHA-256 or 64-bit FNV-1a)
│   │   ├── FsUtils.hpp      # C++17 <filesystem> helpers (read/write/walk/normalize)
│   │   ├── ObjectStore.hpp  # Content-addressable .mygit/objects/ storage
│   │   ├── Index.hpp        # Staging area backed by HashTable (.mygit/index)
│   │   ├── Diff.hpp         # Dynamic Programming LCS line-by-line diff
│   │   └── Repository.hpp   # High-level MiniGit API (init, add, commit, merge, etc.)
│   └── gui/
│       ├── Theme.hpp        # Dark-mode color palette, fonts, spacing constants
│       ├── DagView.hpp      # Interactive pan/zoom Commit DAG canvas
│       ├── SidebarView.hpp  # Status, staging, commit box, branch/merge controls
│       ├── DiffView.hpp     # Color-coded LCS diff & Merkle Tree inspector
│       └── App.hpp          # Main Raylib window loop & state controller
├── src/
│   ├── core/                # Implementations for core engine
│   ├── cli/main.cpp         # CLI entry point (minigit.exe)
│   └── gui/                 # Implementations for Raylib GUI (minigit_gui.exe)
└── tests/
    └── test_minigit.ps1     # Automated end-to-end verification script
```

---

## Phase 1: Foundation & Build Setup
**Goal:** Establish the folder layout, build pipeline, and core utility modules.

- [x] **1.1** Create project directory structure (`include/`, `src/`, `tests/`).
- [x] **1.2** Create `Makefile` configured with `C:\raylib\w64devkit\bin\g++.exe` (`-std=c++17`) with targets:
  - `make cli` -> builds `minigit.exe`
  - `make gui` -> builds `minigit_gui.exe` linked against `libraylib.a` (`-lopengl32 -lgdi32 -lwinmm`)
  - `make all` / `make clean`
- [x] **1.3** Implement `Hash.hpp / Hash.cpp` — deterministic hex hashing for blobs, trees, and commits.
- [x] **1.4** Implement `FsUtils.hpp / FsUtils.cpp` — read/write text/binary files, create directories, list files recursively (ignoring `.mygit/`), normalize relative paths.
- [x] **1.5** Verify compilation of both an empty CLI entry point and a minimal Raylib window.

**Milestone Check:** `minigit.exe --help` prints usage and `minigit_gui.exe` opens a blank dark-themed window cleanly.

---

## Phase 2: Core Data Structures & Persistence Layer
**Goal:** Implement the Data Structures that power MiniGit and connect them to `.mygit/`.

- [x] **2.1 Custom Hash Table (`HashTable.hpp`)**
  - Generic `HashTable<K, V>` using separate chaining, polynomial/FNV hash function, load-factor tracking, and automatic rehashing.
  - Operations: `insert`, `get`, `contains`, `remove`, `keys`, `size`.
- [x] **2.2 Staging Area (`Index.hpp / Index.cpp`)**
  - Backed by `HashTable<std::string, std::string>` mapping `relativePath -> blobHash`.
  - Plain-text load/save to `.mygit/index`.
- [x] **2.3 Object Store (`ObjectStore.hpp / ObjectStore.cpp`)**
  - Saves and reads `blob`, `tree`, and `commit` objects in `.mygit/objects/<hash>`.
  - Deduplicates identical content automatically.
- [x] **2.4 N-ary / Merkle Tree (`MerkleTree.hpp / MerkleTree.cpp`)**
  - `TreeNode` representing files (leaves) and directories (internal nodes).
  - Builds a tree from the staging `Index`, computes bottom-up child hashes, serializes/deserializes tree objects, and flattens a tree back into `path -> blobHash`.
- [x] **2.5 Commit DAG (`CommitDAG.hpp / CommitDAG.cpp`)**
  - `Commit` struct: `{ hash, message, treeHash, parents[], timestamp }`.
  - Loads commits into an in-memory DAG (adjacency list via `HashTable`), resolves `HEAD` and `.mygit/refs/heads/<branch>`.
  - Supports BFS/DFS traversal for history and ancestry lookup.

**Milestone Check:** Unit test program inserts/retrieves from `HashTable`, builds a `MerkleTree` with matching root hashes for identical snapshots, and traverses a multi-commit `CommitDAG`.

---

## Phase 3: MVP Version Control Commands & CLI
**Goal:** Deliver a complete, working Git workflow from the terminal.

- [x] **3.1 `init`** — Creates `.mygit/`, `.mygit/objects/`, `.mygit/refs/heads/`, `.mygit/HEAD` (`ref: refs/heads/main`), and empty `.mygit/index`.
- [x] **3.2 `add <path | .>`** — Hashes file(s), writes blob object(s) to `.mygit/objects/`, and updates `.mygit/index`.
- [x] **3.3 `commit -m "<message>"`** — Builds a `MerkleTree` from the staging index, writes tree & commit objects, and updates current branch ref.
- [x] **3.4 `status`** — Compares Working Directory vs. Staging Index vs. `HEAD` Commit Tree to classify files as:
  - *Staged (new / modified / deleted)*
  - *Modified (not staged)*
  - *Untracked*
- [x] **3.5 `log`** — Traverses the Commit DAG from `HEAD` backwards and prints commit hash, parents, timestamp, and message.
- [x] **3.6 `checkout <branch | commitHash>`** — Restores working directory files from the target commit's `MerkleTree`, updates `index` and `HEAD` (supports branch switch & detached HEAD).
- [x] **3.7 CLI Router (`src/cli/main.cpp`)** — Clean argument parsing, helpful error messages, and exit codes.

**Milestone Check:** Run `init -> add -> commit -> modify -> status -> log -> checkout` on a test folder and verify files are accurately tracked and restored.

---

## Phase 4: Branching, 3-Way Merge (LCA) & Diff (LCS)
**Goal:** Showcase graph algorithms and dynamic programming.

- [ ] **4.1 `branch [name]`**
  - No args: lists all branches with `*` on current branch.
  - With `<name>`: creates `.mygit/refs/heads/<name>` pointing to current `HEAD` commit.
- [ ] **4.2 Lowest Common Ancestor (LCA) in `CommitDAG`**
  - BFS from both branch tips to collect ancestor sets & distances, returning the closest common ancestor commit.
- [ ] **4.3 `merge <branch>`**
  - Detects already-up-to-date and **fast-forward** merges.
  - Performs **3-way merge** using `base` (LCA), `ours` (`HEAD`), and `theirs` (`<branch>`):
    - Auto-merges non-overlapping file changes.
    - Inserts conflict markers (`<<<<<<< HEAD`, `=======`, `>>>>>>> <branch>`) when both sides modified the same file differently.
    - Creates a 2-parent merge commit in the DAG.
- [ ] **4.4 `diff [file]` (Dynamic Programming LCS)**
  - Implements line-by-line **Longest Common Subsequence (LCS)** DP table in `Diff.hpp / Diff.cpp`.
  - Outputs unified-style `+` (added), `-` (removed), and unchanged context lines comparing working tree vs. index (or commit vs. commit).

**Milestone Check:** Create a `feature` branch, diverge commits on `main` and `feature`, run `diff`, then `merge feature` into `main` and verify both clean 3-way merges and conflict handling.

---

## Phase 5: Raylib Visual GUI (`minigit_gui.exe`)
**Goal:** Build a polished, interactive desktop interface that brings the data structures to life.

- [ ] **5.1 App Shell & Theme (`Theme.hpp`, `App.hpp`)**
  - Modern dark-mode UI palette (Catppuccin / GitHub-Dark inspired), custom crisp layout panels, top toolbar with repo path selector & `Init Repo` button.
- [ ] **5.2 Interactive Commit DAG Canvas (`DagView.hpp`)**
  - Layered topological layout of commits (columns for branches, rows for history).
  - Smooth mouse-drag panning & scroll-wheel zooming.
  - Color-coded commit nodes, curved parent edges (including 2-parent merge edges), branch badges (`main`, `feature`), and `HEAD` indicator.
  - Click any node to inspect its details, Merkle Tree, or click **Checkout**.
- [ ] **5.3 Staging & Working Tree Sidebar (`SidebarView.hpp`)**
  - Live file list grouped into *Staged*, *Modified*, and *Untracked*.
  - One-click **Stage** / **Stage All** buttons, text input for commit message, and **Commit** button.
  - **Branch & Merge Controls:** Create branch input, branch switcher dropdown/list, and **Merge** button (with visual highlight of the LCA node on the DAG!).
- [ ] **5.4 Diff & Merkle Tree Inspector Panel (`DiffView.hpp`)**
  - Tab 1 — **LCS Diff Viewer:** Click any modified file to view green (`+`) and red (`-`) diff lines with line numbers.
  - Tab 2 — **Merkle Tree Viewer:** Expandable tree of directories/files showing each node's computed hash (great for demonstrating Merkle hashing in your course viva!).
- [ ] **5.5 Toast Notifications & Live Refresh**
  - Status bar / toast feedback for commits, checkouts, merges, and conflicts.

**Milestone Check:** Open a repository in `minigit_gui.exe`, stage files, commit, create a branch, diverge, inspect the LCS diff & Merkle Tree hashes, and merge visually—all without touching the terminal.

---

## Phase 6: Testing, Polish & Course Demo Prep
**Goal:** Ensure reliability and make the project easy to present and grade.

- [ ] **6.1 Automated Test Suite (`tests/test_minigit.ps1`)**
  - Scripted end-to-end tests covering all MVP + Branch/Merge/Diff scenarios and edge cases (empty repo, detached HEAD, merge conflicts).
- [ ] **6.2 Optional Stretch Goals (if time allows)**
  - `log --graph` ASCII DAG renderer in CLI
  - `.gitignore` pattern filtering
  - `reset` / `revert` commands
- [ ] **6.3 Documentation (`README.md`)**
  - Build & run instructions for CLI and Raylib GUI.
  - Architecture overview + Big-O time/space complexity table for `HashTable`, `MerkleTree`, `CommitDAG` (BFS/LCA), and `LCS Diff`.
  - Viva/demo walkthrough script.

---

## Quick Complexity Summary (For Your Report / Viva)
| Component | Data Structure / Algorithm | Time Complexity |
| :--- | :--- | :--- |
| Staging Index & Object Lookup | Custom Hash Table (Separate Chaining) | $O(1)$ average insert/lookup |
| Directory Snapshot & Deduplication | N-ary Merkle Tree | $O(N)$ build ($N$ = staged files), $O(1)$ subtree equality check |
| Commit History (`log`) | Commit DAG + BFS/DFS | $O(V + E)$ |
| 3-Way Merge Base (`merge`) | Commit DAG + BFS LCA | $O(V + E)$ |
| File Comparison (`diff`) | Dynamic Programming (LCS) | $O(m \cdot n)$ ($m, n$ = line counts) |
