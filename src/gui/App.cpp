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
        stashCount_ = 0;
        dagView_.rebuild(*repo_);
        return;
    }

    try {
        status_ = repo_->status();
        branches_ = repo_->listBranches();
        stashCount_ = repo_->listStashes().size();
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

        FsUtils::writeFile(demoDir / "README.md", "# MiniGit Studio Demo\nVersion 1.0\n");
        FsUtils::writeFile(demoDir / "src" / "app.cpp", "#include <iostream>\nint main() {\n    std::cout << \"v1\";\n}\n");
        demo.add(".");
        demo.commit("Initial commit (base snapshot)");
        demo.createTag("v1.0");

        demo.createBranch("feature");

        FsUtils::writeFile(demoDir / "README.md", "# MiniGit Studio Demo\nVersion 1.1\nAdded main docs.\n");
        demo.add(".");
        demo.commit("Update README on main");

        demo.checkout("feature");
        FsUtils::writeFile(demoDir / "src" / "helper.cpp", "// Helper module\nint add(int a, int b) { return a + b; }\n");
        demo.add(".");
        demo.commit("Add helper.cpp on feature");

        demo.checkout("main");
        FsUtils::writeFile(demoDir / "src" / "app.cpp",
            "#include <iostream>\nint main() {\n    std::cout << \"v2 - live LCS diff!\";\n    return 0;\n}\n");

        repoPathInput_ = demoDir.string();
        openRepo(repoPathInput_);
        auto diffs = repo_->diffWorking("src/app.cpp");
        if (!diffs.empty()) {
            inspectorView_.setDiff(diffs[0]);
        }
        setToast("Demo repo created! Click 'Merge' next to 'feature' to see LCA + 3-way merge!", Theme::AccentGreen);
    } catch (const std::exception& ex) {
        setToast(std::string("Demo error: ") + ex.what(), Theme::AccentRed);
    }
}

void App::drawTopBar(int screenW) {
    Rectangle bar = { 12.0f, 10.0f, static_cast<float>(screenW) - 24.0f, 54.0f };
    drawCard(bar, Theme::BgCard);

    DrawCircle(34, 37, 7, Theme::AccentGreen);
    drawUiBold("MiniGit Studio", 50.0f, 25.0f, 22.0f, Theme::TextPrimary);

    float inputX = 220.0f;
    float inputW = std::max(160.0f, static_cast<float>(screenW) - 825.0f);
    if (drawTextInput({ inputX, 20.0f, inputW, 34.0f }, repoPathInput_, "Repository folder path (or drop folder)...", repoPathFocused_, 240)) {
        openRepo(repoPathInput_);
    }

    float bx = inputX + inputW + 10.0f;
    if (drawButton({ bx, 20.0f, 68.0f, 34.0f }, "Open", Theme::BtnSecondary, Theme::BtnSecondaryHv, 14.5f)) {
        openRepo(repoPathInput_);
    }
    bx += 76.0f;
    if (drawButton({ bx, 20.0f, 92.0f, 34.0f }, "Init Repo", Theme::BtnPrimary, Theme::BtnPrimaryHov, 14.5f)) {
        try {
            if (!repo_) repo_ = std::make_unique<Repository>(repoPathInput_);
            repo_->init();
            refreshState();
            setToast("Initialized empty .mygit repository!", Theme::AccentGreen);
        } catch (const std::exception& ex) {
            setToast(std::string("Init failed: ") + ex.what(), Theme::AccentRed);
        }
    }
    bx += 100.0f;
    if (drawButton({ bx, 20.0f, 104.0f, 34.0f }, "Demo Repo", Theme::BtnBlue, Theme::BtnBlueHov, 14.5f)) {
        createDemoRepository();
    }
    bx += 112.0f;
    if (drawButton({ bx, 20.0f, 76.0f, 34.0f }, "Refresh", Theme::BtnSecondary, Theme::BtnSecondaryHv, 14.5f)) {
        refreshState();
        setToast("Repository state refreshed.", Theme::AccentBlue);
    }
    bx += 84.0f;
    const char* themeLabel = Theme::isLightMode ? "Dark" : "Light";
    if (drawButton({ bx, 20.0f, 68.0f, 34.0f }, themeLabel, Theme::BtnSecondary, Theme::BtnSecondaryHv, 14.0f)) {
        Theme::toggleTheme();
        setToast(Theme::isLightMode ? "Switched to Daylight Light theme." : "Switched to GitHub Dark theme.", Theme::AccentBlue);
    }

    std::string branchLabel = (repo_ && repo_->isInitialized()) ? ("Branch: " + status_.branch) : "Not Initialized";
    Color pillColor = (repo_ && repo_->isInitialized()) ? Theme::AccentBlue : Theme::TextMuted;
    float pillW = measureUiText(branchLabel, 13.0f, true) + 16.0f;
    drawBadge(bar.x + bar.width - pillW - 14.0f, 26.0f, branchLabel, pillColor);
}

void App::drawLeftSidebar(Rectangle bounds) {
    drawCard(bounds, Theme::BgCard);

    drawUiBold("Working Tree & Staging", bounds.x + 16.0f, bounds.y + 12.0f, 16.0f, Theme::TextPrimary);
    DrawLineEx({ bounds.x + 14.0f, bounds.y + 40.0f }, { bounds.x + bounds.width - 14.0f, bounds.y + 40.0f }, 1.0f, Theme::Border);

    float listH = std::max(40.0f, bounds.height - 42.0f - 154.0f);
    Rectangle listRect = { bounds.x + 6.0f, bounds.y + 44.0f, bounds.width - 12.0f, listH };

    if (CheckCollisionPointRec(GetMousePosition(), listRect)) {
        float wheel = GetMouseWheelMove();
        if (std::fabs(wheel) > 0.001f) {
            leftScrollY_ = std::max(0.0f, leftScrollY_ - wheel * 26.0f);
        }
    }

    BeginScissorMode(
        static_cast<int>(listRect.x), static_cast<int>(listRect.y),
        std::max(1, static_cast<int>(listRect.width)), std::max(1, static_cast<int>(listRect.height))
    );

    float y = listRect.y + 6.0f - leftScrollY_;

    if (!repo_ || !repo_->isInitialized()) {
        drawUiText("No active .mygit repository.", bounds.x + 16.0f, y, 15.0f, Theme::TextMuted);
    } else if (status_.isClean()) {
        drawUiBold("Working tree clean!", bounds.x + 16.0f, y, 15.5f, Theme::AccentGreen);
    } else {
        auto drawSection = [&](const char* title, Color titleCol, const std::vector<std::string>& files, bool showStageBtn, bool showDiffOnClick) {
            if (files.empty()) return;
            std::string hdr = std::string(title) + " (" + std::to_string(files.size()) + ")";
            drawUiBold(hdr, bounds.x + 16.0f, y, 13.5f, titleCol);
            y += 24.0f;
            for (const auto& f : files) {
                Rectangle rowRect = { bounds.x + 10.0f, y, bounds.width - 20.0f, 30.0f };
                bool hovered = CheckCollisionPointRec(GetMousePosition(), rowRect);
                if (hovered) {
                    DrawRectangleRounded(rowRect, 0.3f, 6, Theme::BgCardAlt);
                }

                std::string label = truncateText(f, showStageBtn ? 24 : 30);
                drawUiText(label, bounds.x + 18.0f, y + 7.0f, 15.0f, Theme::TextPrimary);

                if (showDiffOnClick && hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    if (GetMousePosition().x < bounds.x + bounds.width - 48.0f) {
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
                    if (drawButton({ bounds.x + bounds.width - 42.0f, y + 3.0f, 28.0f, 24.0f }, "+",
                                   Theme::BtnPrimary, Theme::BtnPrimaryHov, 15.0f)) {
                        try {
                            repo_->add(f);
                            refreshState();
                            setToast("Staged: " + f, Theme::AccentGreen);
                        } catch (const std::exception& ex) {
                            setToast(std::string("Stage failed: ") + ex.what(), Theme::AccentRed);
                        }
                    }
                }
                y += 32.0f;
            }
            y += 10.0f;
        };

        drawSection("STAGED (NEW)", Theme::AccentGreen, status_.stagedNew, false, false);
        drawSection("STAGED (MODIFIED)", Theme::AccentGreen, status_.stagedModified, false, false);
        drawSection("STAGED (DELETED)", Theme::AccentRed, status_.stagedDeleted, false, false);
        drawSection("MODIFIED (CLICK FOR DIFF)", Theme::AccentAmber, status_.modifiedNotStaged, true, true);
        drawSection("DELETED (NOT STAGED)", Theme::AccentRed, status_.deletedNotStaged, true, false);
        drawSection("UNTRACKED", Theme::AccentBlue, status_.untracked, true, false);
    }

    EndScissorMode();

    // Bottom Stash + Commit Box inside card
    float bottomY = bounds.y + bounds.height - 150.0f;
    DrawLineEx({ bounds.x + 14.0f, bottomY }, { bounds.x + bounds.width - 14.0f, bottomY }, 1.0f, Theme::Border);

    float halfW = (bounds.width - 38.0f) * 0.5f;
    if (drawButton({ bounds.x + 14.0f, bottomY + 10.0f, halfW, 30.0f }, "Stash Changes",
                   Theme::BtnSecondary, Theme::BtnSecondaryHv, 13.5f)) {
        try {
            if (repo_ && repo_->isInitialized()) {
                auto entry = repo_->stashPush();
                inspectorView_.clearDiff();
                refreshState();
                setToast("Stashed working tree (" + shortHash(entry.treeHash, 8) + ").", Theme::AccentAmber);
            }
        } catch (const std::exception& ex) {
            setToast(std::string("Stash: ") + ex.what(), Theme::AccentRed);
        }
    }

    std::string popLabel = "Pop Stash (" + std::to_string(stashCount_) + ")";
    if (drawButton({ bounds.x + 24.0f + halfW, bottomY + 10.0f, halfW, 30.0f }, popLabel.c_str(),
                   Theme::BtnSecondary, Theme::BtnSecondaryHv, 13.5f)) {
        try {
            if (repo_ && repo_->isInitialized()) {
                auto entry = repo_->stashPop();
                refreshState();
                setToast("Restored stash: " + entry.message, Theme::AccentGreen);
            }
        } catch (const std::exception& ex) {
            setToast(std::string("Stash pop: ") + ex.what(), Theme::AccentRed);
        }
    }

    bool enterCommit = drawTextInput(
        { bounds.x + 14.0f, bottomY + 48.0f, bounds.width - 28.0f, 34.0f },
        commitMsgInput_, "Write a commit message...", commitMsgFocused_, 100
    );

    if (drawButton({ bounds.x + 14.0f, bottomY + 92.0f, halfW, 36.0f }, "Stage All",
                   Theme::BtnSecondary, Theme::BtnSecondaryHv, 14.5f)) {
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

    bool clickCommit = drawButton({ bounds.x + 24.0f + halfW, bottomY + 92.0f, halfW, 36.0f }, "Commit",
                                  Theme::BtnPrimary, Theme::BtnPrimaryHov, 14.5f);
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
    drawCard(bounds, Theme::BgCard);

    drawUiBold("Commit & Branches", bounds.x + 16.0f, bounds.y + 12.0f, 16.0f, Theme::TextPrimary);
    DrawLineEx({ bounds.x + 14.0f, bounds.y + 40.0f }, { bounds.x + bounds.width - 14.0f, bounds.y + 40.0f }, 1.0f, Theme::Border);

    float y = bounds.y + 52.0f;
    float x = bounds.x + 16.0f;
    float innerW = bounds.width - 32.0f;

    drawUiBold("SELECTED COMMIT", x, y, 13.0f, Theme::AccentBlue);
    y += 22.0f;

    if (repo_ && repo_->isInitialized() && !selectedCommitHash_.empty()) {
        try {
            Commit c = repo_->dag().getCommit(selectedCommitHash_);
            drawMonoText("Hash: " + shortHash(c.hash, 12), x, y, 14.5f, Theme::TextPrimary);
            y += 20.0f;
            drawMonoText("Tree: " + shortHash(c.treeHash, 12), x, y, 14.0f, Theme::TextMuted);
            y += 20.0f;
            std::string pStr = "Parents: ";
            if (c.parents.empty()) pStr += "(root)";
            else {
                for (std::size_t i = 0; i < c.parents.size(); ++i) {
                    if (i > 0) pStr += ", ";
                    pStr += shortHash(c.parents[i], 7);
                }
            }
            drawMonoText(pStr, x, y, 13.5f, Theme::TextMuted);
            y += 20.0f;
            drawUiText(c.timestamp, x, y, 13.5f, Theme::TextMuted);
            y += 22.0f;
            drawUiText(truncateText(c.message, 30), x, y, 15.0f, Theme::TextPrimary);
            y += 30.0f;

            if (drawButton({ x, y, innerW, 32.0f }, "Checkout Commit", Theme::BtnSecondary, Theme::BtnSecondaryHv, 14.0f)) {
                repo_->checkout(c.hash);
                refreshState();
                setToast("Checked out " + shortHash(c.hash, 8) + " (detached HEAD)", Theme::AccentAmber);
            }
            y += 38.0f;
            if (drawButton({ x, y, innerW, 30.0f }, "Inspect Merkle Tree", Theme::BtnBlue, Theme::BtnBlueHov, 14.0f)) {
                loadSelectedCommitMerkle();
                inspectorView_.setActiveTab(1);
            }
            y += 36.0f;

            bool enterTag = drawTextInput({ x, y, innerW - 64.0f, 28.0f }, newTagInput_, "Tag (e.g. v1.1)...", newTagFocused_, 32);
            bool clickTag = drawButton({ x + innerW - 56.0f, y, 56.0f, 28.0f }, "Tag", Theme::BtnSecondary, Theme::BtnSecondaryHv, 13.0f);
            if ((clickTag || enterTag) && !newTagInput_.empty()) {
                try {
                    repo_->createTag(newTagInput_, c.hash);
                    setToast("Tagged " + shortHash(c.hash, 8) + " as '" + newTagInput_ + "'", Theme::AccentAmber);
                    newTagInput_.clear();
                    refreshState();
                } catch (const std::exception& ex) {
                    setToast(std::string("Tag error: ") + ex.what(), Theme::AccentRed);
                }
            }
            y += 38.0f;
        } catch (...) {
            drawUiText("Commit unavailable.", x, y, 14.5f, Theme::TextMuted);
            y += 26.0f;
        }
    } else {
        drawUiText("Click any node in the graph.", x, y, 14.5f, Theme::TextMuted);
        y += 30.0f;
    }

    DrawLineEx({ bounds.x + 14.0f, y }, { bounds.x + bounds.width - 14.0f, y }, 1.0f, Theme::Border);
    y += 14.0f;

    drawUiBold("BRANCHES & 3-WAY MERGE", x, y, 13.0f, Theme::AccentPurple);
    y += 24.0f;

    bool enterBranch = drawTextInput({ x, y, innerW - 76.0f, 32.0f }, newBranchInput_, "New branch...", newBranchFocused_, 32);
    bool clickCreate = drawButton({ x + innerW - 68.0f, y, 68.0f, 32.0f }, "Create", Theme::BtnPrimary, Theme::BtnPrimaryHov, 13.5f);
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
    y += 44.0f;

    if (repo_ && repo_->isInitialized()) {
        std::string currBranch = repo_->dag().currentBranch();
        for (const auto& b : branches_) {
            if (y + 32.0f > bounds.y + bounds.height - 10.0f) break;
            bool isCurr = (b == currBranch);

            if (isCurr) {
                drawUiBold("* " + b, x, y + 6.0f, 15.0f, Theme::AccentGreen);
            } else {
                drawUiText("  " + b, x, y + 6.0f, 15.0f, Theme::TextPrimary);
                if (drawButton({ x + innerW - 122.0f, y, 58.0f, 28.0f }, "Switch", Theme::BtnSecondary, Theme::BtnSecondaryHv, 13.0f)) {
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
                if (drawButton({ x + innerW - 58.0f, y, 58.0f, 28.0f }, "Merge", Theme::BtnBlue, Theme::BtnBlueHov, 13.0f)) {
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
            y += 36.0f;
        }
    }
}

void App::drawStatusBar(int screenW, int screenH) {
    float barY = static_cast<float>(screenH - 34);
    DrawRectangle(0, static_cast<int>(barY), screenW, 34, Theme::BgCard);
    DrawLineEx({ 0, barY }, { static_cast<float>(screenW), barY }, 1.0f, Theme::Border);

    DrawCircle(20, static_cast<int>(barY + 17), 5, toastColor_);
    drawUiText(truncateText(toastMessage_, 105), 34.0f, barY + 9.0f, 14.5f, Theme::TextPrimary);

    std::string stats = "Commits: " + std::to_string(dagView_.commitCount()) +
                        "   |   Branches: " + std::to_string(branches_.size());
    float sw = measureUiText(stats, 14.0f, false);
    drawUiText(stats, static_cast<float>(screenW) - sw - 18.0f, barY + 9.0f, 14.0f, Theme::TextMuted);
}

void App::run() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1360, 840, "MiniGit Studio - Visual Version Control");
    SetTargetFPS(60);
    Theme::loadFonts();

    while (!WindowShouldClose()) {
        // Drag-and-drop folder (or file inside a repo) to open immediately
        if (IsFileDropped()) {
            FilePathList dropped = LoadDroppedFiles();
            if (dropped.count > 0 && dropped.paths[0] != nullptr) {
                std::filesystem::path droppedPath(dropped.paths[0]);
                if (FsUtils::isFile(droppedPath) && droppedPath.has_parent_path()) {
                    droppedPath = droppedPath.parent_path();
                }
                repoPathInput_ = droppedPath.string();
                openRepo(repoPathInput_);
            }
            UnloadDroppedFiles(dropped);
        }

        const int w = GetScreenWidth();
        const int h = GetScreenHeight();

        const float gap = 12.0f;
        const float topEnd = 64.0f + gap;
        const float statusH = 34.0f;
        const float bottomH = std::max(185.0f, static_cast<float>(h) * 0.27f);
        const float mainH = std::max(220.0f, static_cast<float>(h) - topEnd - bottomH - gap - statusH - gap);

        const float leftW = 305.0f;
        const float rightW = 295.0f;
        const float centerW = std::max(280.0f, static_cast<float>(w) - leftW - rightW - gap * 4.0f);

        BeginDrawing();
        ClearBackground(Theme::BgCanvas);

        drawTopBar(w);
        drawLeftSidebar({ gap, topEnd, leftW, mainH });

        if (dagView_.draw({ gap * 2.0f + leftW, topEnd, centerW, mainH },
                          selectedCommitHash_, highlightedLcaHash_,
                          dagSearchInput_, dagSearchFocused_)) {
            loadSelectedCommitMerkle();
        }

        drawRightPanel({ gap * 3.0f + leftW + centerW, topEnd, rightW, mainH });
        inspectorView_.draw({ gap, topEnd + mainH + gap, static_cast<float>(w) - gap * 2.0f, bottomH });
        drawStatusBar(w, h);

        EndDrawing();
    }

    Theme::unloadFonts();
    CloseWindow();
}

} // namespace minigit::gui
