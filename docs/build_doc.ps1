# Generates MiniGit_Documentation.docx using pure .NET OpenXML (zero external dependencies).
# Re-run this script whenever a phase/step or Q&A is added so the Word doc stays accurate and clean.

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$projectRoot = Split-Path -Parent $PSScriptRoot
$outputPath  = Join-Path $projectRoot "MiniGit_Documentation.docx"

function Escape-Xml([string]$text) {
    if ($null -eq $text) { return "" }
    return [System.Security.SecurityElement]::Escape($text)
}

$body = New-Object System.Text.StringBuilder

function Add-Title([string]$title, [string]$subtitle) {
    [void]$body.AppendLine(@"
<w:p>
  <w:pPr><w:spacing w:before="0" w:after="80"/></w:pPr>
  <w:r>
    <w:rPr><w:b/><w:color w:val="1F4E79"/><w:sz w:val="52"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr>
    <w:t>$(Escape-Xml $title)</w:t>
  </w:r>
</w:p>
<w:p>
  <w:pPr>
    <w:spacing w:before="0" w:after="240"/>
    <w:pBdr><w:bottom w:val="single" w:sz="12" w:space="6" w:color="1F4E79"/></w:pBdr>
  </w:pPr>
  <w:r>
    <w:rPr><w:i/><w:color w:val="595959"/><w:sz w:val="24"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr>
    <w:t>$(Escape-Xml $subtitle)</w:t>
  </w:r>
</w:p>
"@)
}

function Add-H1([string]$text) {
    [void]$body.AppendLine(@"
<w:p>
  <w:pPr>
    <w:spacing w:before="280" w:after="100"/>
    <w:pBdr><w:bottom w:val="single" w:sz="6" w:space="4" w:color="D9E2F3"/></w:pBdr>
  </w:pPr>
  <w:r>
    <w:rPr><w:b/><w:color w:val="1F4E79"/><w:sz w:val="34"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr>
    <w:t>$(Escape-Xml $text)</w:t>
  </w:r>
</w:p>
"@)
}

function Add-H2([string]$text) {
    [void]$body.AppendLine(@"
<w:p>
  <w:pPr><w:spacing w:before="200" w:after="60"/></w:pPr>
  <w:r>
    <w:rPr><w:b/><w:color w:val="2E75B6"/><w:sz w:val="26"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr>
    <w:t>$(Escape-Xml $text)</w:t>
  </w:r>
</w:p>
"@)
}

function Add-Paragraph([string]$text, [bool]$boldPrefix = $false, [string]$prefix = "") {
    if ($boldPrefix -and $prefix -ne "") {
        [void]$body.AppendLine(@"
<w:p>
  <w:pPr><w:spacing w:before="40" w:after="100"/></w:pPr>
  <w:r>
    <w:rPr><w:b/><w:color w:val="222222"/><w:sz w:val="22"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr>
    <w:t xml:space="preserve">$(Escape-Xml $prefix)</w:t>
  </w:r>
  <w:r>
    <w:rPr><w:color w:val="222222"/><w:sz w:val="22"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr>
    <w:t xml:space="preserve">$(Escape-Xml $text)</w:t>
  </w:r>
</w:p>
"@)
    } else {
        [void]$body.AppendLine(@"
<w:p>
  <w:pPr><w:spacing w:before="40" w:after="100"/></w:pPr>
  <w:r>
    <w:rPr><w:color w:val="222222"/><w:sz w:val="22"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr>
    <w:t>$(Escape-Xml $text)</w:t>
  </w:r>
</w:p>
"@)
    }
}

function Add-Bullet([string]$label, [string]$text) {
    $bulletChar = [char]0x2022
    [void]$body.AppendLine(@"
<w:p>
  <w:pPr>
    <w:ind w:left="420" w:hanging="220"/>
    <w:spacing w:before="20" w:after="60"/>
  </w:pPr>
  <w:r>
    <w:rPr><w:b/><w:color w:val="1F4E79"/><w:sz w:val="22"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr>
    <w:t xml:space="preserve">$bulletChar  $(Escape-Xml $label)</w:t>
  </w:r>
  <w:r>
    <w:rPr><w:color w:val="222222"/><w:sz w:val="22"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr>
    <w:t xml:space="preserve">$(Escape-Xml $text)</w:t>
  </w:r>
</w:p>
"@)
}

function Add-Callout([string]$title, [string]$text, [string]$bgHex = "EDF4FC", [string]$borderHex = "2E75B6") {
    [void]$body.AppendLine(@"
<w:p>
  <w:pPr>
    <w:shd w:val="clear" w:color="auto" w:fill="$bgHex"/>
    <w:pBdr>
      <w:left w:val="single" w:sz="24" w:space="10" w:color="$borderHex"/>
      <w:top w:val="single" w:sz="4" w:space="6" w:color="D9E2F3"/>
      <w:right w:val="single" w:sz="4" w:space="10" w:color="D9E2F3"/>
      <w:bottom w:val="single" w:sz="4" w:space="6" w:color="D9E2F3"/>
    </w:pBdr>
    <w:ind w:left="180" w:right="180"/>
    <w:spacing w:before="120" w:after="140"/>
  </w:pPr>
  <w:r>
    <w:rPr><w:b/><w:color w:val="1F4E79"/><w:sz w:val="22"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr>
    <w:t>$(Escape-Xml $title)</w:t>
  </w:r>
  <w:r><w:br/></w:r>
  <w:r>
    <w:rPr><w:color w:val="222222"/><w:sz w:val="21"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr>
    <w:t>$(Escape-Xml $text)</w:t>
  </w:r>
</w:p>
"@)
}

function Add-Table([string[]]$headers, [object[]]$rows) {
    [void]$body.AppendLine(@"
<w:tbl>
  <w:tblPr>
    <w:tblW w:w="9360" w:type="dxa"/>
    <w:tblBorders>
      <w:top w:val="single" w:sz="6" w:space="0" w:color="BFBFBF"/>
      <w:left w:val="single" w:sz="6" w:space="0" w:color="BFBFBF"/>
      <w:bottom w:val="single" w:sz="6" w:space="0" w:color="BFBFBF"/>
      <w:right w:val="single" w:sz="6" w:space="0" w:color="BFBFBF"/>
      <w:insideH w:val="single" w:sz="4" w:space="0" w:color="D9D9D9"/>
      <w:insideV w:val="single" w:sz="4" w:space="0" w:color="D9D9D9"/>
    </w:tblBorders>
  </w:tblPr>
"@)
    # Header row
    [void]$body.AppendLine("<w:tr>")
    foreach ($h in $headers) {
        [void]$body.AppendLine(@"
    <w:tc>
      <w:tcPr>
        <w:shd w:val="clear" w:color="auto" w:fill="1F4E79"/>
        <w:tcMar><w:top w:w="80" w:type="dxa"/><w:bottom w:w="80" w:type="dxa"/><w:left w:w="120" w:type="dxa"/><w:right w:w="120" w:type="dxa"/></w:tcMar>
      </w:tcPr>
      <w:p><w:r><w:rPr><w:b/><w:color w:val="FFFFFF"/><w:sz w:val="20"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr><w:t>$(Escape-Xml $h)</w:t></w:r></w:p>
    </w:tc>
"@)
    }
    [void]$body.AppendLine("</w:tr>")

    # Data rows
    $rowIdx = 0
    foreach ($row in $rows) {
        $fill = if ($rowIdx % 2 -eq 1) { "F5F8FC" } else { "FFFFFF" }
        [void]$body.AppendLine("<w:tr>")
        foreach ($cell in $row) {
            [void]$body.AppendLine(@"
    <w:tc>
      <w:tcPr>
        <w:shd w:val="clear" w:color="auto" w:fill="$fill"/>
        <w:tcMar><w:top w:w="70" w:type="dxa"/><w:bottom w:w="70" w:type="dxa"/><w:left w:w="120" w:type="dxa"/><w:right w:w="120" w:type="dxa"/></w:tcMar>
      </w:tcPr>
      <w:p><w:r><w:rPr><w:color w:val="222222"/><w:sz w:val="20"/><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/></w:rPr><w:t>$(Escape-Xml $cell)</w:t></w:r></w:p>
    </w:tc>
"@)
        }
        [void]$body.AppendLine("</w:tr>")
        $rowIdx++
    }
    [void]$body.AppendLine("</w:tbl>")
    Add-Paragraph ""
}

# ==============================================================================
# DOCUMENT CONTENT
# ==============================================================================

Add-Title "MiniGit - Project Documentation & Learning Guide" "Data Structures Course Project (C++17 + Raylib GUI) | Living Document (Updated After Every Step)"

# --- Section 1: Project Overview ---
Add-H1 "1. Project Overview & Toolchain"
Add-Paragraph "MiniGit is a simplified Git-like Version Control System written from scratch in C++17. It stores repository state in a human-readable .mygit/ folder and showcases core Data Structures (Custom Hash Table, N-ary Merkle Tree, Commit DAG, and Dynamic Programming LCS) through both a fast Command-Line Interface (minigit.exe) and an interactive Raylib desktop GUI (minigit_gui.exe)."

Add-Bullet "Compiler: " "w64devkit GCC 15.2.0 (C:\raylib\w64devkit\bin\g++.exe) with C++17 (<filesystem>)"
Add-Bullet "GUI Library: " "Raylib (C:\raylib\raylib\src\raylib.h and libraylib.a)"
Add-Bullet "Build Style: " "Direct .cpp compilation via Makefile (no intermediate .o files generated)"
Add-Bullet "Storage Layout: " ".mygit/HEAD, .mygit/index, .mygit/refs/heads/, .mygit/objects/"

# --- Section 2: Project Phases Roadmap ---
Add-H1 "2. Project Phases & Descriptions"

Add-H2 "Phase 1: Foundation & Build Setup [COMPLETED]"
Add-Paragraph "Establishes the folder architecture, build pipeline, SHA-256 content hashing, C++17 filesystem utilities, and starter CLI/GUI entry points."
Add-Bullet "1.1 Directory Layout: " "Organized into include/ (headers), src/core/ (shared engine), src/cli/ (terminal app), src/gui/ (Raylib app), and tests/."
Add-Bullet "1.2 Direct-Compile Makefile: " "Builds minigit.exe and minigit_gui.exe directly from .cpp files using w64devkit GCC 15.2.0 and Raylib."
Add-Bullet "1.3 SHA-256 Hashing (Hash.hpp / Hash.cpp): " "Zero-dependency SHA-256 implementation with Git-style typed object headers (blob/tree/commit)."
Add-Bullet "1.4 Filesystem Utilities (FsUtils.hpp / FsUtils.cpp): " "C++17 <filesystem> wrappers for binary-safe read/write, directory creation, path normalization, and sorted recursive file scanning."
Add-Bullet "1.5 Verification: " "Verified zero-warning compilation of both minigit.exe and minigit_gui.exe, plus tested minigit.exe hash PHASES.md."

Add-H2 "Phase 2: Core Data Structures & Persistence Layer [COMPLETED]"
Add-Paragraph "Builds the core Data Structures that power MiniGit and connects them to the .mygit/ storage layout."
Add-Bullet "2.1 Custom Hash Table (HashTable.hpp): " "Generic HashTable<K, V> using separate chaining (singly linked-list buckets), 64-bit FNV-1a string hashing, Rule-of-Five memory management, and automatic dynamic rehashing when load factor > 0.75."
Add-Bullet "2.2 Staging Area (Index.hpp / Index.cpp): " "Maps normalized relative filepath -> blobHash using our custom HashTable, persisted to .mygit/index in sorted plain text."
Add-Bullet "2.3 Object Store (ObjectStore.hpp / ObjectStore.cpp): " "Content-addressable storage for blobs, trees, and commits under .mygit/objects/<hash> with automatic deduplication and abbreviated hash prefix resolution."
Add-Bullet "2.4 N-ary / Merkle Tree (MerkleTree.hpp / MerkleTree.cpp): " "Directory snapshots where leaf nodes are files, internal nodes are folders, and hashes propagate bottom-up for instant deduplication and O(1) subtree equality checks."
Add-Bullet "2.5 Commit DAG (CommitDAG.hpp / CommitDAG.cpp): " "Directed Acyclic Graph of Commit nodes supporting branch refs, HEAD resolution, BFS history traversal, ancestry checks, and Lowest Common Ancestor (LCA) for 3-way merges."
Add-Bullet "2.6 Verification (tests/test_phase2.cpp): " "All 4 Phase 2 Data Structure unit tests compiled with zero warnings and passed."

Add-H2 "Phase 3: MVP Version Control Commands & CLI [COMPLETED]"
Add-Paragraph "Implements the full basic Git workflow from the terminal and shared Repository API: init, add, commit, status, log, and checkout."
Add-Bullet "3.1 Repository Engine (Repository.hpp / Repository.cpp): " "Coordinates Index, ObjectStore, MerkleTree, and CommitDAG with structured return types (StatusReport, vector<Commit>) so both CLI and Raylib GUI share identical logic."
Add-Bullet "3.2 init / add / commit: " "Initializes .mygit/, stages files/directories or '.', prevents no-op commits by comparing Merkle root hashes in O(1), persists Merkle Tree + Commit node, and advances branch refs."
Add-Bullet "3.3 status / log / checkout: " "3-way state comparison (HEAD tree vs. staging index vs. working directory), BFS commit history traversal, and full working-directory restoration (supporting both branch switching and detached HEAD)."
Add-Bullet "3.4 CLI Router (src/cli/main.cpp): " "Wired all 6 MVP commands with clean output formatting and verified end-to-end (init -> add -> commit -> modify -> status -> log -> checkout v1 -> checkout main)."

Add-H2 "Phase 4: Branching, 3-Way Merge (LCA) & Diff (LCS) [COMPLETED]"
Add-Paragraph "Showcases graph algorithms and Dynamic Programming: branch management, Lowest Common Ancestor (LCA) on the Commit DAG for fast-forward and 3-way merges (with conflict markers), and line-by-line Longest Common Subsequence (LCS) diff."
Add-Bullet "4.1 DP LCS Diff Engine (Diff.hpp / Diff.cpp): " "Builds an O(m*n) suffix Dynamic Programming table and reconstructs exact Equal, Added (+), and Removed (-) lines with 1-based line numbers."
Add-Bullet "4.2 Branch & 3-Way Merge (Repository.hpp / Repository.cpp): " "Supports branch creation/listing, already-up-to-date and fast-forward detection via isAncestor(), and full 3-way merge using base (LCA), ours (HEAD), and theirs (<branch>) with automatic conflict markers and 2-parent merge commits."
Add-Bullet "4.3 CLI & Verification (src/cli/main.cpp): " "Wired branch, merge, and diff (both working-tree and commit-to-commit) and verified clean 3-way merge, conflict 3-way merge, and LCS diff end-to-end."

Add-H2 "Phase 5: Raylib Visual GUI (minigit_gui.exe) [COMPLETED]"
Add-Paragraph "Builds MiniGit Studio: a dark-themed interactive desktop Git client featuring a pan/zoom Commit DAG visualizer, one-click Staging & Commit sidebar, Branch/Merge controls (highlighting the LCA node in amber), a color-coded LCS Diff viewer, a Merkle Tree hash inspector, and a one-click 'Demo Repo' generator."
Add-Bullet "5.1 Theme & Custom Widgets (include/gui/Theme.hpp): " "GitHub-Dark color palette and zero-dependency rounded buttons, badges, and focusable text input fields."
Add-Bullet "5.2 Interactive Commit DAG Canvas (DagView.hpp / DagView.cpp): " "Layered multi-branch Commit DAG renderer with mouse-drag panning, scroll-wheel zooming, curved 2-parent merge edges, branch pills, HEAD badge, and amber LCA highlighting."
Add-Bullet "5.3 Inspector Panel (InspectorView.hpp / InspectorView.cpp): " "Two-tab bottom panel showing color-coded DP LCS diffs (+ green / - red with line numbers) and the selected commit's N-ary Merkle Tree SHA-256 hashes."
Add-Bullet "5.4 Main App Shell (App.hpp / App.cpp / src/gui/main.cpp): " "Connects Repository to all panels with live refresh, status bar toasts, and a one-click 'Demo Repo' button for instant course viva demonstrations."

Add-H2 "Phase 6: Testing, Polish & Course Demo Prep [COMPLETED]"
Add-Paragraph "Adds an automated 11-case PowerShell end-to-end test suite (tests/test_minigit.ps1 — 11/11 passed), comprehensive README.md with Big-O complexity table, and this living Word documentation."

# --- Section 3: Phase 1 Deep Dive ---
Add-H1 "3. Step-by-Step Walkthrough: What We Built So Far"

Add-H2 "Phase 1 Implementation Details"
Add-Bullet "Makefile: " "Compiles src/core/*.cpp together with src/cli/main.cpp for minigit.exe, or with src/gui/main.cpp and Raylib libraries (-lraylib -lopengl32 -lgdi32 -lwinmm) for minigit_gui.exe."
Add-Bullet "Hash.hpp / Hash.cpp: " "Implements SHA-256 (64-character hex digest). hashObject(type, content) prepends '<type> <size>\0' before hashing so a blob, tree, and commit with identical text can never produce the same hash."
Add-Bullet "FsUtils.hpp / FsUtils.cpp: " "Normalizes Windows backslashes (\) to forward slashes (/) so repository paths stay portable. listWorkingFiles() skips .mygit/ and .git/ and sorts paths alphabetically so Merkle Trees always compute deterministic hashes."
Add-Bullet "Local Git History: " "6 clean atomic local commits created for Phase 1 (b1c3934 through 0d5d336), kept local without pushing to GitHub."

Add-H2 "Phase 2 Implementation Details"
Add-Bullet "HashTable<K, V> (include/ds/HashTable.hpp): " "Built completely from scratch without std::unordered_map. Each bucket holds a linked list of Node{key, value, next}. When count / capacity exceeds 0.75, rehash() doubles the bucket array and redistributes nodes in O(N) so average lookups stay O(1)."
Add-Bullet "Index (include/core/Index.hpp, src/core/Index.cpp): " "Wraps HashTable<string, string> to track staged files and persists them as sorted '<hash> <path>' lines in .mygit/index."
Add-Bullet "ObjectStore (include/core/ObjectStore.hpp, src/core/ObjectStore.cpp): " "Writes plain-text envelopes ('type <t>\nsize <n>\n\n<content>') to .mygit/objects/<hash>. Skips writing if the hash file already exists (deduplication) and supports short-hash prefix lookup (e.g., 8-char hash)."
Add-Bullet "MerkleTree (include/ds/MerkleTree.hpp, src/core/MerkleTree.cpp): " "Builds an N-ary tree from staged paths, sorts every folder's children alphabetically, and hashes bottom-up. Two snapshots with identical files always produce the exact same root hash regardless of staging order."
Add-Bullet "CommitDAG (include/ds/CommitDAG.hpp, src/core/CommitDAG.cpp): " "Caches commits in our custom HashTable, manages HEAD and .mygit/refs/heads/<branch>, and implements BFS history traversal, isAncestor(), and findLCA() (intersecting BFS distance maps from both branch tips)."

Add-H2 "Phase 3 Implementation Details"
Add-Bullet "Repository (include/core/Repository.hpp, src/core/Repository.cpp): " "Acts as the single entry point for all VCS operations. status() compares 3 HashTables (HEAD Merkle Tree, Index, and Working Tree) in O(N) time. commit() checks headCommit.treeHash == newTreeRoot->hash in O(1) to block empty duplicate commits."
Add-Bullet "checkout() Safety: " "When switching to another commit or branch, MiniGit only removes previously tracked files that do not exist in the target snapshot, restores target blobs from ObjectStore, syncs .mygit/index, and updates HEAD (either symbolic branch ref or detached commit hash)."
Add-Bullet "CLI Frontend (src/cli/main.cpp): " "Parses command-line arguments and delegates all work to Repository, printing clean Git-style status and log output."

Add-H2 "Phase 4 Implementation Details"
Add-Bullet "Diff (include/core/Diff.hpp, src/core/Diff.cpp): " "Splits old and new files into lines, fills dp[i][j] bottom-up in O(m*n), and walks forward to emit FileDiff lines. diffCommits() skips identical files in O(1) by comparing blob hashes first."
Add-Bullet "3-Way Merge Algorithm (Repository::merge): " "Uses CommitDAG::findLCA(ours, theirs) to locate the common ancestor snapshot, then compares (base, ours, theirs) for every file path: if only one side changed, takes that side; if both changed differently, inserts <<<<<<< / ======= / >>>>>>> conflict markers and records a 2-parent merge commit."

Add-H2 "Phase 5 & 6 Implementation Details"
Add-Bullet "MiniGit Studio GUI (minigit_gui.exe): " "Built on Raylib with custom immediate-mode widgets (no extra GUI library needed). Calls the exact same Repository class as minigit.exe, so every click executes real HashTable, MerkleTree, CommitDAG, and LCS Diff operations."
Add-Bullet "Automated Verification (tests/test_minigit.ps1): " "Runs 11 end-to-end checks in an isolated temp directory covering init, status, add, commit, LCS diff, log, detached checkout, branch switch, fast-forward merge, clean 3-way merge, and conflict 3-way merge (11/11 passed)."
Add-Bullet "Project Documentation (README.md & MiniGit_Documentation.docx): " "Complete build instructions, CLI/GUI walkthroughs, and Big-O complexity summary for course grading and viva."

# --- Section 4: Questions, Answers & Best Practices ---
Add-H1 "4. Questions, Answers & Design Decisions Log"

Add-H2 "Q1: Why are there 2 main.cpp files?"
Add-Paragraph "In C++, every standalone .exe program must have exactly one int main() function as its starting point. Because our project builds two separate programs that share the same core engine, we have two separate main.cpp files (and they are never compiled together):"
Add-Bullet "src/cli/main.cpp -> minigit.exe (Terminal CLI): " "Compiled with src/core/*.cpp + src/cli/main.cpp. Lightweight, runs in PowerShell/CMD, and does not need Raylib or OpenGL - ideal for terminal commands and automated testing."
Add-Bullet "src/gui/main.cpp -> minigit_gui.exe (Raylib Desktop App): " "Compiled with src/core/*.cpp + src/gui/main.cpp + Raylib. Opens the visual window to display the Commit DAG, staging sidebar, Merkle Tree, and diffs."

Add-Callout "Why this separation is a best practice:" "All the real Data Structures and Git logic live in src/core/ and include/ds/. Both main.cpp files are just thin frontends calling the exact same core engine - so fixing a bug or adding a feature in core/ automatically works in both the CLI and the Raylib GUI!"

Add-H2 "Q2: Why did g++ fail with 'rex.w is only supported in 64-bit mode' during Phase 1, and how did we fix it?"
Add-Paragraph "Your system PATH had an older 32-bit MinGW (C:\MinGW\bin, GCC 6.3.0) listed before w64devkit (C:\raylib\w64devkit\bin, GCC 15.2.0). When 64-bit g++ generated 64-bit assembly and called as.exe, Windows found the 32-bit assembler in C:\MinGW\bin instead."
Add-Callout "Fix & Takeaway:" "Adding '-B C:/raylib/w64devkit/bin/' and prepending w64devkit to PATH inside the Makefile forces GCC 15.2.0 to always invoke its own 64-bit assembler and linker."

Add-H2 "Q3: Why do we compile .cpp files directly without .o object files?"
Add-Paragraph "For a medium-sized course project like MiniGit, compiling .cpp files directly into the final executable keeps the workspace clean (no build/ folder or scattered .o files) while still compiling in just a few seconds."

Add-H2 "Q4: Why does Git/MiniGit use SHA-256 content hashing with typed headers?"
Add-Paragraph "Content-addressable hashing means an object's ID is derived from its exact bytes. Identical files automatically share the same hash (deduplication), and even a 1-character change produces a completely different hash. Prefixing with '<type> <size>\0' guarantees a file blob, directory tree, and commit never collide."

Add-H2 "Q5: Why use Separate Chaining + Dynamic Rehashing in our custom HashTable?"
Add-Paragraph "When two different file paths hash to the same bucket index (a collision), Separate Chaining links them in a short singly linked list inside that bucket. If the table gets too full (load factor > 0.75), chains would get long and degrade toward O(N). Doubling the bucket array (rehashing) keeps chains ~1 node long, guaranteeing O(1) average lookup and insert."

Add-H2 "Q6: How does a Merkle Tree speed up status, diff, and storage?"
Add-Paragraph "Because every directory node's hash is computed from its children's hashes, two commits that did not touch a subdirectory (for example, 'docs/') share the exact same subtree hash. MiniGit can compare entire folders in O(1) just by comparing their hashes and never stores duplicate copies of unchanged directories."

Add-H2 "Q7: How does Lowest Common Ancestor (LCA) work on a Commit DAG?"
Add-Paragraph "Unlike a simple binary tree, a Commit DAG can have merge commits with 2 parents. To find the LCA of branches A and B, we run BFS backwards from A to record every ancestor's hop distance, run BFS backwards from B to do the same, and pick the common ancestor with the smallest combined distance. That commit becomes the 'base' snapshot for 3-way merges."

Add-H2 "Q8: What is an .hpp file (and why does HashTable.hpp have no .cpp)?"
Add-Paragraph "An .hpp file is a C++ Header File (the C++ equivalent of .h in C). In C++, code is split into two files: the .hpp file (the blueprint/interface declaring class names, structs, and function signatures) and the .cpp file (the implementation containing the actual function bodies). Using .hpp instead of .h signals that the header uses C++-only features like classes, namespaces, and templates."
Add-Callout "Why HashTable.hpp has no HashTable.cpp:" "HashTable<K, V> is a C++ template. The compiler must see the full template implementation at compile time whenever it creates a concrete type like HashTable<string, string> or HashTable<string, Commit>, so template classes live completely inside their .hpp file (header-only)."

Add-H2 "Q9: How does 'minigit status' know if a file is Staged, Modified, or Untracked?"
Add-Paragraph "MiniGit compares three HashTables (each mapping filepath -> blobHash): (1) HEAD commit's flattened Merkle Tree, (2) the Staging Index (.mygit/index), and (3) the current Working Directory on disk. Index vs HEAD tells us what is Staged (new/modified/deleted). Working Directory vs Index tells us what is Modified/Deleted not staged, or Untracked (on disk but not in Index)."

Add-H2 "Q10: How does 3-Way Merge decide which version of a file to keep?"
Add-Paragraph "Comparing only 'ours' and 'theirs' is not enough because you cannot tell which branch actually changed a file. By also loading 'base' (the Lowest Common Ancestor from CommitDAG::findLCA), we get 4 simple rules: (1) ours == theirs -> keep it; (2) ours == base -> theirs changed it, so take theirs; (3) theirs == base -> ours changed it, so take ours; (4) all three differ -> real conflict, so write conflict markers for the user to resolve."

Add-H2 "Q11: Why use Dynamic Programming (LCS) for 'minigit diff'?"
Add-Paragraph "A naive line-by-line index comparison breaks as soon as you insert 1 line at the top of a file (every remaining line shifts and looks modified). Longest Common Subsequence (LCS) uses a 2D DP table dp[i][j] to find the maximum number of matching lines in order, so only the truly added (+) and removed (-) lines are highlighted."

# --- Section 5: Complexity Summary ---
Add-H1 "5. Data Structures & Complexity Summary"
Add-Table `
    @("Component", "Data Structure / Algorithm", "Time Complexity") `
    @(
        @("Staging Index & Object Lookup", "Custom Hash Table (Separate Chaining)", "O(1) average insert / lookup"),
        @("Directory Snapshot & Deduplication", "N-ary Merkle Tree", "O(N) build, O(1) subtree equality"),
        @("Commit History (log)", "Commit DAG + BFS / DFS", "O(V + E)"),
        @("3-Way Merge Base (merge)", "Commit DAG + BFS LCA", "O(V + E)"),
        @("File Comparison (diff)", "Dynamic Programming (LCS)", "O(m * n) for m, n lines")
    )

# ==============================================================================
# PACKAGE AS VALID OPENXML (.docx)
# ==============================================================================

$contentTypesXml = @'
<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
  <Default Extension="xml" ContentType="application/xml"/>
  <Override PartName="/word/document.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/>
</Types>
'@

$relsXml = @'
<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="word/document.xml"/>
</Relationships>
'@

$documentXml = @"
<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">
  <w:body>
$($body.ToString())
    <w:sectPr>
      <w:pgSz w:w="12240" w:h="15840"/>
      <w:pgMar w:top="1080" w:right="1080" w:bottom="1080" w:left="1080"/>
    </w:sectPr>
  </w:body>
</w:document>
"@

# Validate XML before writing the archive so we never emit a broken .docx
$xmlCheck = New-Object System.Xml.XmlDocument
$xmlCheck.LoadXml($documentXml)

if (Test-Path $outputPath) {
    Remove-Item -Force $outputPath
}

$zip = [System.IO.Compression.ZipFile]::Open($outputPath, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    function Add-ZipEntry([string]$entryName, [string]$xmlContent) {
        $entry = $zip.CreateEntry($entryName, [System.IO.Compression.CompressionLevel]::Optimal)
        $writer = New-Object System.IO.StreamWriter($entry.Open(), (New-Object System.Text.UTF8Encoding($false)))
        $writer.Write($xmlContent)
        $writer.Dispose()
    }
    Add-ZipEntry "[Content_Types].xml" $contentTypesXml
    Add-ZipEntry "_rels/.rels" $relsXml
    Add-ZipEntry "word/document.xml" $documentXml
} finally {
    $zip.Dispose()
}

Write-Output "Successfully built and XML-validated: $outputPath"
