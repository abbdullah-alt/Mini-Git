# MiniGit Automated End-to-End Test Suite (PowerShell)
# Tests: init, add, commit, status, log, checkout, branch, diff (LCS), fast-forward merge,
#        clean 3-way merge (LCA), conflict 3-way merge, and detached HEAD.

$ErrorActionPreference = 'Stop'

$projectRoot = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $projectRoot "minigit.exe"
if (-not (Test-Path $exe)) {
    throw "minigit.exe not found at $exe. Build with 'mingw32-make cli' first."
}

$passed = 0
$failed = 0

function Assert-True([bool]$cond, [string]$msg) {
    if ($cond) {
        Write-Host "[PASS] $msg" -ForegroundColor Green
        $script:passed++
    } else {
        Write-Host "[FAIL] $msg" -ForegroundColor Red
        $script:failed++
    }
}

$tmp = Join-Path $env:TEMP ("minigit_e2e_" + [System.Guid]::NewGuid().ToString("N").Substring(0, 8))
New-Item -ItemType Directory -Force -Path "$tmp\src" | Out-Null

Push-Location $tmp
try {
    # 1. init
    $out = (& $exe init) -join "`n"
    Assert-True ((Test-Path ".mygit\HEAD") -and (Test-Path ".mygit\objects")) "init creates .mygit structure"

    # 2. untracked status + add + commit
    Set-Content "README.md" -Value @("# MiniGit", "Line 2")
    Set-Content "src\main.cpp" -Value "int v = 1;"
    $st1 = (& $exe status) -join "`n"
    Assert-True ($st1 -match "untracked:\s+README.md") "status detects untracked files"

    & $exe add . | Out-Null
    $st2 = (& $exe status) -join "`n"
    Assert-True ($st2 -match "new file:\s+src/main.cpp") "add stages nested files with normalized paths"

    $c1Out = (& $exe commit -m "Initial commit") -join "`n"
    $c1Hash = ($c1Out -split ' ')[1].TrimEnd(']')
    Assert-True ($c1Hash.Length -eq 8) "commit records root commit ($c1Hash)"

    # 3. diff (LCS) + second commit
    Set-Content "README.md" -Value @("# MiniGit", "Line 2 edited", "Line 3 added")
    $diffOut = (& $exe diff README.md) -join "`n"
    Assert-True (($diffOut -match "\- .*Line 2") -and ($diffOut -match "\+ .*Line 3 added")) "LCS diff detects removed and added lines"

    & $exe add README.md | Out-Null
    & $exe commit -m "Update README" | Out-Null

    # 4. log + detached checkout + branch switch back
    $logOut = (& $exe log) -join "`n"
    Assert-True (($logOut -match "Update README") -and ($logOut -match "Initial commit")) "log traverses Commit DAG via BFS"

    & $exe checkout $c1Hash | Out-Null
    Assert-True ((Get-Content "README.md").Count -eq 2) "checkout <hash> restores earlier Merkle Tree snapshot"
    & $exe checkout main | Out-Null
    Assert-True ((Get-Content "README.md").Count -eq 3) "checkout main restores latest branch snapshot"

    # 5. Fast-forward merge
    & $exe branch ff_branch | Out-Null
    & $exe checkout ff_branch | Out-Null
    Set-Content "ff.txt" -Value "fast forward file"
    & $exe add ff.txt | Out-Null
    & $exe commit -m "FF commit" | Out-Null
    & $exe checkout main | Out-Null
    $ffMerge = (& $exe merge ff_branch) -join "`n"
    Assert-True (($ffMerge -match "Fast-forward") -and (Test-Path "ff.txt")) "fast-forward merge advances branch cleanly"

    # 6. Clean 3-way merge using Commit DAG LCA
    & $exe branch feature | Out-Null
    Set-Content "main_only.txt" -Value "main side"
    & $exe add main_only.txt | Out-Null
    & $exe commit -m "Main branch commit" | Out-Null

    & $exe checkout feature | Out-Null
    Set-Content "feature_only.txt" -Value "feature side"
    & $exe add feature_only.txt | Out-Null
    & $exe commit -m "Feature branch commit" | Out-Null

    & $exe checkout main | Out-Null
    $cleanMerge = (& $exe merge feature) -join "`n"
    Assert-True (($cleanMerge -match "3-way merge succeeded") -and (Test-Path "main_only.txt") -and (Test-Path "feature_only.txt")) "clean 3-way merge combines diverged branches via LCA"

    # 7. Conflict 3-way merge
    & $exe branch conflict_br | Out-Null
    Set-Content "src\main.cpp" -Value "int v = 100;"
    & $exe add src\main.cpp | Out-Null
    & $exe commit -m "Main edits main.cpp" | Out-Null

    & $exe checkout conflict_br | Out-Null
    Set-Content "src\main.cpp" -Value "int v = 200;"
    & $exe add src\main.cpp | Out-Null
    & $exe commit -m "Conflict branch edits main.cpp" | Out-Null

    & $exe checkout main | Out-Null
    $confMerge = (& $exe merge conflict_br) -join "`n"
    $confText = (Get-Content "src\main.cpp") -join "`n"
    Assert-True (($confMerge -match "CONFLICTS") -and ($confText -match "<<<<<<< HEAD") -and ($confText -match ">>>>>>> conflict_br")) "3-way merge detects conflict and writes conflict markers"
} finally {
    Pop-Location
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $tmp
}

Write-Host "`nSummary: $passed passed, $failed failed." -ForegroundColor Cyan
if ($failed -gt 0) {
    exit 1
}
