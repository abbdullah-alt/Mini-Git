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

Add-H2 "Phase 2: Core Data Structures & Persistence Layer [NEXT]"
Add-Paragraph "Builds the core Data Structures that power MiniGit and connects them to the .mygit/ storage layout."
Add-Bullet "2.1 Custom Hash Table (HashTable.hpp): " "Generic HashTable<K, V> using separate chaining, load-factor tracking, and automatic rehashing."
Add-Bullet "2.2 Staging Area (Index.hpp / Index.cpp): " "Maps relative filepath -> blobHash using our custom HashTable, persisted to .mygit/index."
Add-Bullet "2.3 Object Store (ObjectStore.hpp / ObjectStore.cpp): " "Content-addressable storage for blobs, trees, and commits under .mygit/objects/<hash>."
Add-Bullet "2.4 N-ary / Merkle Tree (MerkleTree.hpp / MerkleTree.cpp): " "Directory snapshots where leaf nodes are files, internal nodes are folders, and hashes propagate bottom-up for instant deduplication and comparison."
Add-Bullet "2.5 Commit DAG (CommitDAG.hpp / CommitDAG.cpp): " "Directed Acyclic Graph of Commit nodes supporting branch refs, HEAD resolution, and BFS/DFS traversals."

Add-H2 "Phase 3: MVP Version Control Commands & CLI [PLANNED]"
Add-Paragraph "Implements the full basic Git workflow from the terminal: init, add, commit, status, log, and checkout."

Add-H2 "Phase 4: Branching, 3-Way Merge (LCA) & Diff (LCS) [PLANNED]"
Add-Paragraph "Showcases graph algorithms and Dynamic Programming: branch creation/switching, Lowest Common Ancestor (LCA) on the Commit DAG for fast-forward and 3-way merges (with conflict markers), and line-by-line Longest Common Subsequence (LCS) diff."

Add-H2 "Phase 5: Raylib Visual GUI (minigit_gui.exe) [PLANNED]"
Add-Paragraph "Builds a dark-themed interactive desktop Git client featuring a pan/zoom Commit DAG visualizer, one-click Staging & Commit sidebar, Branch/Merge controls (highlighting the LCA node), an LCS Diff viewer, and an expandable Merkle Tree hash inspector."

Add-H2 "Phase 6: Testing, Polish & Course Demo Prep [PLANNED]"
Add-Paragraph "Adds an automated PowerShell test suite, optional stretch goals (log --graph, .gitignore, reset/revert), and final README/viva presentation materials."

# --- Section 3: Phase 1 Deep Dive ---
Add-H1 "3. Step-by-Step Walkthrough: What We Built So Far"

Add-H2 "Phase 1 Implementation Details"
Add-Bullet "Makefile: " "Compiles src/core/*.cpp together with src/cli/main.cpp for minigit.exe, or with src/gui/main.cpp and Raylib libraries (-lraylib -lopengl32 -lgdi32 -lwinmm) for minigit_gui.exe."
Add-Bullet "Hash.hpp / Hash.cpp: " "Implements SHA-256 (64-character hex digest). hashObject(type, content) prepends '<type> <size>\0' before hashing so a blob, tree, and commit with identical text can never produce the same hash."
Add-Bullet "FsUtils.hpp / FsUtils.cpp: " "Normalizes Windows backslashes (\) to forward slashes (/) so repository paths stay portable. listWorkingFiles() skips .mygit/ and .git/ and sorts paths alphabetically so Merkle Trees always compute deterministic hashes."
Add-Bullet "Local Git History: " "6 clean atomic local commits created (b1c3934 through 0d5d336), kept local without pushing to GitHub."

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
