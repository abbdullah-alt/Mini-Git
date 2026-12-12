#include "gui/App.hpp"
#include "core/FsUtils.hpp"
#include "core/Hash.hpp"
#include "gui/Theme.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace minigit::gui {

App::App(const std::string& initialRepoPath) {
    repoPathInput_ = initialRepoPath;
    openRepo(initialRepoPath);
}

void App::setToast(const std::string& msg, Color color) {
    toastMessage_ = msg;
    toastColor_ = color;
}

void App::openRepo(const std::string& path) {
    try {
        repo_ = std::make_unique<Repository>(path);
        selectedCommitHash_.clear();
        highlightedLcaHash_.clear();
        inspectorView_.clearDiff();
        inspectorView_.clearMerkleTree();
        dagView_.resetView();
        refreshState();
        if (repo_->isInitialized()) {
            setToast("Loaded MiniGit repository: " + repo_->root().string(), Theme::AccentGreen);
        } else {
            setToast("Folder not initialized yet. Click 'Init Repo' or 'Demo Repo' to start.", Theme::AccentAmber);
        }
    } catch (const std::exception& ex) {
        setToast(std::string("Error opening repo: ") + ex.what(), Theme::AccentRed);
    }
}

void App::refreshState() {
    if (!repo_ || !repo_->isInitialized()) {
        status_ = StatusReport{};
        branches_.clear();
        dagView_.rebuild(*repo_);
        return;
    }

    try {
        status_ = repo_->status();
        branches_ = repo_->listBranches();
        dagView_.rebuild(*repo_);

        if (selectedCommitHash_.empty() && !status_.headHash.empty()) {
            selectedCommitHash_ = status_.headHash;
        }
        loadSelectedCommitMerkle();
    } catch (const std::exception& ex) {
        setToast(std::string("Refresh error: ") + ex.what(), Theme::AccentRed);
    }
}

void App::loadSelectedCommitMerkle() {
    if (!repo_ || !repo_->isInitialized() || selectedCommitHash_.empty()) {
        inspectorView_.clearMerkleTree();
        return;
    }
    try {
        Commit c = repo_->dag().getCommit(selectedCommitHash_);
        auto tree = MerkleTree::load(c.treeHash, repo_->store());
        inspectorView_.setMerkleTree(shortHash(c.hash, 8) + " - " + truncateText(c.message, 32), tree.get());
    } catch (...) {
        inspectorView_.clearMerkleTree();
    }
}

void App::createDemoRepository() {
    try {
        const std::filesystem::path demoDir = std::filesystem::temp_directory_path() / "MiniGit_Studio_Demo";
        std::error_code ec;
        std::filesystem::remove_all(demoDir, ec);
        FsUtils::createDirectories(demoDir / "src");

        Repository demo(demoDir);
        demo.init();

        // Commit 1: Initial base
        FsUtils::writeFile(demoDir / "README.md", "# MiniGit Studio Demo\nVersion 1.0\n");
        FsUtils::writeFile(demoDir / "src" / "app.cpp", "#include <iostream>\nint main() {\n    std::cout << \"v1\";\n}\n");
        demo.add(".");
        demo.commit("Initial commit (base snapshot)");

        // Create feature branch
        demo.createBranch("feature");

        // Commit 2 on main
        FsUtils::writeFile(demoDir / "README.md", "# MiniGit Studio Demo\nVersion 1.1\nAdded main docs.\n");
        demo.add(".");
        demo.commit("Update README on main");

        // Commit 3 on feature
        demo.checkout("feature");
        FsUtils::writeFile(demoDir / "src" / "helper.cpp", "// Helper module\nint add(int a, int b) { return a + b; }\n");
        demo.add(".");
        demo.commit("Add helper.cpp on feature");

        // Switch back to main and leave an unstaged edit so LCS Diff works immediately!
        demo.checkout("main");
        FsUtils::writeFile(demoDir / "src" / "app.cpp",
            "#include <iostream>\nint main() {\n    std::cout << \"v2 - live LCS diff!\";\n    return 0;\n}\n");

        repoPathInput_ = demoDir.string();
        openRepo(repoPathInput_);
        auto diffs = repo_->diffWorking("src/app.cpp");
        if (!diffs.empty()) {
            inspectorView_.setDiff(diffs[0]);
        }
        setToast("Demo repo created! Try clicking 'Merge' next to 'feature' to see LCA + 3-way merge!", Theme::AccentGreen);
    } catch (const std::exception& ex) {
        setToast(std::string("Demo error: ") + ex.what(), Theme::AccentRed);
    }
}

void App::drawTopBar(int screenW) {
    DrawRectangle(0, 0, screenW, 54, Theme::BgPanel);
    DrawLineEx({ 0, 54 }, { static_cast<float>(screenW), 54 }, 1.0f, Theme::Border);

    DrawCircle(24, 27, 8, Theme::AccentGreen);
    DrawText("MiniGit Studio", 40, 17, 20, Theme::TextPrimary);

    float inputX = 200.0f;
    float inputW = std::max(180.0f, static_cast<float>(screenW) - 670.0f);
    if (drawTextInput({ inputX, 12.0f, inputW, 30.0f }, repoPathInput_, "Repository folder path...", repoPathFocused_, 240)) {
        openRepo(repoPathInput_);
    }

    float bx = inputX + inputW + 8.0f;
    if (drawButton({ bx, 12.0f, 64.0f, 30.0f }, "Open", Theme::BtnSecondary, Theme::BtnSecondaryHv, 13)) {
        openRepo(repoPathInput_);
    }
    bx += 72.0f;
    if (drawButton({ bx, 12.0f, 84.0f, 30.0f }, "Init Repo", Theme::BtnPrimary, Theme::BtnPrimaryHov, 13)) {
        try {
            if (!repo_) repo_ = std::make_unique<Repository>(repoPathInput_);
            repo_->init();
            refreshState();
            setToast("Initialized empty .mygit repository!", Theme::AccentGreen);
        } catch (const std::exception& ex) {
            setToast(std::string("Init failed: ") + ex.what(), Theme::AccentRed);
        }
    }
    bx += 92.0f;
    if (drawButton({ bx, 12.0f, 94.0f, 30.0f }, "Demo Repo", Theme::BtnBlue, Theme::BtnBlueHov, 13)) {
        createDemoRepository();
    }
    bx += 102.0f;
    if (drawButton({ bx, 12.0f, 74.0f, 30.0f }, "Refresh", Theme::BtnSecondary, Theme::BtnSecondaryHv, 13)) {
        refreshState();
        setToast("Repository state refreshed.", Theme::AccentBlue);
    }

    // Current Branch Pill on far right
    std::string branchLabel = (repo_ && repo_->isInitialized()) ? ("Branch: " + status_.branch) : "Not Initialized";
    Color pillColor = (repo_ && repo_->isInitialized()) ? Theme::AccentBlue : Theme::TextMuted;
    drawBadge(static_cast<float>(screenW - MeasureText(branchLabel.c_str(), 12) - 24), 17.0f, branchLabel, pillColor);
}

void App::drawLeftSidebar(Rectangle bounds) {
    DrawRectangleRec(bounds, Theme::BgPanel);
    DrawRectangleLinesEx(bounds, 1.0f, Theme::Border);

    DrawRectangle(static_cast<int>(bounds.x), static_cast<int>(bounds.y), static_cast<int>(bounds.width), 32, Theme::BgPanelAlt);
    DrawLineEx({ bounds.x, bounds.y + 32 }, { bounds.x + bounds.width, bounds.y + 32 }, 1.0f, Theme::Border);
    DrawText("WORKING TREE & STAGING", static_cast<int>(bounds.x + 12), static_cast<int>(bounds.y + 9), 13, Theme::TextMuted);

    // Reserve bottom 104px for Commit message box + Commit & Stage All buttons
    float listH = std::max(40.0f, bounds.height - 32.0f - 108.0f);
    Rectangle listRect = { bounds.x + 1.0f, bounds.y + 33.0f, bounds.width - 2.0f, listH };

    if (CheckCollisionPointRec(GetMousePosition(), listRect)) {
        float wheel = GetMouseWheelMove();
        if (std::fabs(wheel) > 0.001f) {
            leftScrollY_ = std::max(0.0f, leftScrollY_ - wheel * 24.0f);
        }
    }

    BeginScissorMode(
        static_cast<int>(listRect.x), static_cast<int>(listRect.y),
        std::max(1, static_cast<int>(listRect.width)), std::max(1, static_cast<int>(listRect.height))
    );

    float y = listRect.y + 10.0f - leftScrollY_;

    if (!repo_ || !repo_->isInitialized()) {
        DrawText("No active .mygit repo.", static_cast<int>(bounds.x + 14), static_cast<int>(y), 14, Theme::TextMuted);
    } else if (status_.isClean()) {
        DrawText("Working tree clean!", static_cast<int>(bounds.x + 14), static_cast<int>(y), 14, Theme::AccentGreen);
    } else {
        auto drawSection = [&](const char* title, Color titleCol, const std::vector<std::string>& files, bool showStageBtn, bool showDiffOnClick) {
            if (files.empty()) return;
            std::string hdr = std::string(title) + " (" + std::to_string(files.size()) + ")";
            DrawText(hdr.c_str(), static_cast<int>(bounds.x + 12), static_cast<int>(y), 13, titleCol);
            y += 22.0f;
            for (const auto& f : files) {
                Rectangle rowRect = { bounds.x + 8.0f, y, bounds.width - 16.0f, 24.0f };
                bool hovered = CheckCollisionPointRec(GetMousePosition(), rowRect);
                if (hovered) {
                    DrawRectangleRounded(rowRect, 0.2f, 4, Theme::BgPanelAlt);
                }

                std::string label = truncateText(f, showStageBtn ? 24 : 30);
                DrawText(label.c_str(), static_cast<int>(bounds.x + 16), static_cast<int>(y + 5), 13, Theme::TextPrimary);

                if (showDiffOnClick && hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    // Avoid triggering diff if clicking the Stage button on the right
                    if (GetMousePosition().x < bounds.x + bounds.width - 42.0f) {
                        try {
                            auto diffs = repo_->diffWorking(f);
                            if (!diffs.empty()) {
                                inspectorView_.setDiff(diffs[0]);
                                setToast("Showing LCS diff for " + f, Theme::AccentBlue);
                            }
                        } catch (...) {}
                    }
                }

                if (showStageBtn) {
                    if (drawButton({ bounds.x + bounds.width - 36.0f, y + 2.0f, 26.0f, 20.0f }, "+",
                                   Theme::BtnPrimary, Theme::BtnPrimaryHov, 13)) {
                        try {
                            repo_->add(f);
                            refreshState();
                            setToast("Staged: " + f, Theme::AccentGreen);
                        } catch (const std::exception& ex) {
                            setToast(std::string("Stage failed: ") + ex.what(), Theme::AccentRed);
                        }
                    }
                }
                y += 26.0f;
            }
            y += 8.0f;
        };

        drawSection("STAGED (NEW)", Theme::AccentGreen, status_.stagedNew, false, false);
        drawSection("STAGED (MODIFIED)", Theme::AccentGreen, status_.stagedModified, false, false);
        drawSection("STAGED (DELETED)", Theme::AccentRed, status_.stagedDeleted, false, false);
        drawSection("MODIFIED (CLICK FOR DIFF)", Theme::AccentAmber, status_.modifiedNotStaged, true, true);
        drawSection("DELETED (NOT STAGED)", Theme::AccentRed, status_.deletedNotStaged, true, false);
        drawSection("UNTRACKED", Theme::AccentBlue, status_.untracked, true, false);
    }

    EndScissorMode();

    // Bottom Commit Box
    float bottomY = bounds.y + bounds.height - 106.0f;
    DrawLineEx({ bounds.x, bottomY }, { bounds.x + bounds.width, bottomY }, 1.0f, Theme::Border);

    bool enterCommit = drawTextInput(
        { bounds.x + 10.0f, bottomY + 10.0f, bounds.width - 20.0f, 30.0f },
        commitMsgInput_, "Commit message...", commitMsgFocused_, 100
    );

    float halfW = (bounds.width - 28.0f) * 0.5f;
    if (drawButton({ bounds.x + 10.0f, bottomY + 50.0f, halfW, 32.0f }, "Stage All",
                   Theme::BtnSecondary, Theme::BtnSecondaryHv, 13)) {
        try {
            if (repo_ && repo_->isInitialized()) {
                auto staged = repo_->add(".");
                refreshState();
                setToast("Staged " + std::to_string(staged.size()) + " file(s).", Theme::AccentGreen);
            }
        } catch (const std::exception& ex) {
            setToast(std::string("Stage All error: ") + ex.what(), Theme::AccentRed);
        }
    }

    bool clickCommit = drawButton({ bounds.x + 18.0f + halfW, bottomY + 50.0f, halfW, 32.0f }, "Commit",
                                  Theme::BtnPrimary, Theme::BtnPrimaryHov, 13);
    if (clickCommit || enterCommit) {
        try {
            if (repo_ && repo_->isInitialized()) {
                std::string newHash = repo_->commit(commitMsgInput_);
                commitMsgInput_.clear();
                selectedCommitHash_ = newHash;
                highlightedLcaHash_.clear();
                inspectorView_.clearDiff();
                refreshState();
                setToast("Committed " + shortHash(newHash, 8) + "!", Theme::AccentGreen);
            }
        } catch (const std::exception& ex) {
            setToast(std::string("Commit error: ") + ex.what(), Theme::AccentRed);
        }
    }
}

void App::drawRightPanel(Rectangle bounds) {
    DrawRectangleRec(bounds, Theme::BgPanel);
    DrawRectangleLinesEx(bounds, 1.0f, Theme::Border);

    DrawRectangle(static_cast<int>(bounds.x), static_cast<int>(bounds.y), static_cast<int>(bounds.width), 32, Theme::BgPanelAlt);
    DrawLineEx({ bounds.x, bounds.y + 32 }, { bounds.x + bounds.width, bounds.y + 32 }, 1.0f, Theme::Border);
    DrawText("COMMIT & BRANCHES", static_cast<int>(bounds.x + 12), static_cast<int>(bounds.y + 9), 13, Theme::TextMuted);

    float y = bounds.y + 42.0f;
    float x = bounds.x + 12.0f;
    float innerW = bounds.width - 24.0f;

    // 1. Selected Commit Details
    DrawText("SELECTED COMMIT", static_cast<int>(x), static_cast<int>(y), 12, Theme::AccentBlue);
    y += 20.0f;

    if (repo_ && repo_->isInitialized() && !selectedCommitHash_.empty()) {
        try {
            Commit c = repo_->dag().getCommit(selectedCommitHash_);
            DrawText(("Hash:  " + shortHash(c.hash, 12)).c_str(), static_cast<int>(x), static_cast<int>(y), 13, Theme::TextPrimary);
            y += 18.0f;
            DrawText(("Tree:  " + shortHash(c.treeHash, 12)).c_str(), static_cast<int>(x), static_cast<int>(y), 13, Theme::TextMuted);
            y += 18.0f;
            std::string pStr = "Parents: ";
            if (c.parents.empty()) pStr += "(root)";
            else {
                for (std::size_t i = 0; i < c.parents.size(); ++i) {
                    if (i > 0) pStr += ", ";
                    pStr += shortHash(c.parents[i], 7);
                }
            }
            DrawText(pStr.c_str(), static_cast<int>(x), static_cast<int>(y), 13, Theme::TextMuted);
            y += 18.0f;
            DrawText(("Date:  " + c.timestamp).c_str(), static_cast<int>(x), static_cast<int>(y), 12, Theme::TextMuted);
            y += 20.0f;
            DrawText(truncateText(c.message, 30).c_str(), static_cast<int>(x), static_cast<int>(y), 13, Theme::TextPrimary);
            y += 26.0f;

            if (drawButton({ x, y, innerW, 28.0f }, "Checkout Commit", Theme::BtnSecondary, Theme::BtnSecondaryHv, 13)) {
                repo_->checkout(c.hash);
                refreshState();
                setToast("Checked out " + shortHash(c.hash, 8) + " (detached HEAD)", Theme::AccentAmber);
            }
            y += 34.0f;
            if (drawButton({ x, y, innerW, 26.0f }, "Inspect Merkle Tree", Theme::BtnBlue, Theme::BtnBlueHov, 13)) {
                loadSelectedCommitMerkle();
                inspectorView_.setActiveTab(1);
            }
            y += 36.0f;
        } catch (...) {
            DrawText("Commit unavailable.", static_cast<int>(x), static_cast<int>(y), 13, Theme::TextMuted);
            y += 24.0f;
        }
    } else {
        DrawText("Click a node in the DAG.", static_cast<int>(x), static_cast<int>(y), 13, Theme::TextMuted);
        y += 28.0f;
    }

    // Divider
    DrawLineEx({ bounds.x, y }, { bounds.x + bounds.width, y }, 1.0f, Theme::Border);
    y += 12.0f;

    // 2. Branch & Merge Controls
    DrawText("BRANCHES & 3-WAY MERGE", static_cast<int>(x), static_cast<int>(y), 12, Theme::AccentPurple);
    y += 20.0f;

    bool enterBranch = drawTextInput({ x, y, innerW - 68.0f, 28.0f }, newBranchInput_, "New branch...", newBranchFocused_, 32);
    bool clickCreate = drawButton({ x + innerW - 62.0f, y, 62.0f, 28.0f }, "Create", Theme::BtnPrimary, Theme::BtnPrimaryHov, 12);
    if ((clickCreate || enterBranch) && !newBranchInput_.empty()) {
        try {
            if (repo_ && repo_->isInitialized()) {
                repo_->createBranch(newBranchInput_);
                setToast("Created branch '" + newBranchInput_ + "'", Theme::AccentGreen);
                newBranchInput_.clear();
                refreshState();
            }
        } catch (const std::exception& ex) {
            setToast(std::string("Branch error: ") + ex.what(), Theme::AccentRed);
        }
    }
    y += 38.0f;

    if (repo_ && repo_->isInitialized()) {
        std::string currBranch = repo_->dag().currentBranch();
        for (const auto& b : branches_) {
            if (y + 28.0f > bounds.y + bounds.height - 6.0f) break;
            bool isCurr = (b == currBranch);

            DrawText((isCurr ? "* " + b : "  " + b).c_str(), static_cast<int>(x), static_cast<int>(y + 5), 13,
                     isCurr ? Theme::AccentGreen : Theme::TextPrimary);

            if (!isCurr) {
                if (drawButton({ x + innerW - 112.0f, y, 52.0f, 24.0f }, "Switch", Theme::BtnSecondary, Theme::BtnSecondaryHv, 12)) {
                    try {
                        std::string h = repo_->checkout(b);
                        selectedCommitHash_ = h;
                        highlightedLcaHash_.clear();
                        refreshState();
                        setToast("Switched to branch '" + b + "'", Theme::AccentBlue);
                    } catch (const std::exception& ex) {
                        setToast(std::string("Checkout error: ") + ex.what(), Theme::AccentRed);
                    }
                }
                if (drawButton({ x + innerW - 54.0f, y, 54.0f, 24.0f }, "Merge", Theme::BtnBlue, Theme::BtnBlueHov, 12)) {
                    try {
                        MergeResult res = repo_->merge(b);
                        highlightedLcaHash_ = res.lcaHash;
                        selectedCommitHash_ = res.commitHash;
                        refreshState();
                        if (res.kind == MergeKind::AlreadyUpToDate) {
                            setToast("Already up to date with '" + b + "'.", Theme::TextMuted);
                        } else if (res.kind == MergeKind::FastForward) {
                            setToast("Fast-forward merge from '" + b + "' (LCA: " + shortHash(res.lcaHash, 8) + ")", Theme::AccentGreen);
                        } else if (res.kind == MergeKind::ThreeWayClean) {
                            setToast("3-way merge succeeded! LCA " + shortHash(res.lcaHash, 8) + " highlighted in amber.", Theme::AccentGreen);
                        } else {
                            setToast("3-way merge had " + std::to_string(res.conflicts.size()) +
                                     " conflict(s)! LCA " + shortHash(res.lcaHash, 8) + " highlighted.", Theme::AccentAmber);
                        }
                    } catch (const std::exception& ex) {
                        setToast(std::string("Merge error: ") + ex.what(), Theme::AccentRed);
                    }
                }
            }
            y += 30.0f;
        }
    }
}

void App::drawStatusBar(int screenW, int screenH) {
    float barY = static_cast<float>(screenH - 28);
    DrawRectangle(0, static_cast<int>(barY), screenW, 28, Theme::BgPanelAlt);
    DrawLineEx({ 0, barY }, { static_cast<float>(screenW), barY }, 1.0f, Theme::Border);

    DrawCircle(16, static_cast<int>(barY + 14), 5, toastColor_);
    DrawText(truncateText(toastMessage_, 95).c_str(), 28, static_cast<int>(barY + 7), 13, Theme::TextPrimary);

    std::string stats = "Commits: " + std::to_string(dagView_.commitCount()) +
                        "  |  Branches: " + std::to_string(branches_.size());
    int sw = MeasureText(stats.c_str(), 13);
    DrawText(stats.c_str(), screenW - sw - 14, static_cast<int>(barY + 7), 13, Theme::TextMuted);
}

void App::run() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 800, "MiniGit Studio - Visual Version Control (C++17 + Raylib)");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        const int w = GetScreenWidth();
        const int h = GetScreenHeight();

        const float topH = 54.0f;
        const float statusH = 28.0f;
        const float bottomH = std::max(170.0f, static_cast<float>(h) * 0.27f);
        const float mainH = std::max(200.0f, static_cast<float>(h) - topH - bottomH - statusH);

        const float leftW = 285.0f;
        const float rightW = 270.0f;
        const float centerW = std::max(260.0f, static_cast<float>(w) - leftW - rightW);

        BeginDrawing();
        ClearBackground(Theme::BgCanvas);

        drawTopBar(w);
        drawLeftSidebar({ 0.0f, topH, leftW, mainH });

        if (dagView_.draw({ leftW, topH, centerW, mainH }, selectedCommitHash_, highlightedLcaHash_)) {
            loadSelectedCommitMerkle();
        }

        drawRightPanel({ leftW + centerW, topH, rightW, mainH });
        inspectorView_.draw({ 0.0f, topH + mainH, static_cast<float>(w), bottomH });
        drawStatusBar(w, h);

        EndDrawing();
    }

    CloseWindow();
}

} // namespace minigit::gui
