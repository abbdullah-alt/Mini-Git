#include "gui/DagView.hpp"
#include "core/Hash.hpp"
#include "ds/HashTable.hpp"
#include "gui/Theme.hpp"

#include <algorithm>
#include <cmath>

namespace minigit::gui {

Color DagView::laneColor(int lane) const {
    static const Color palette[] = {
        Theme::AccentBlue,
        Theme::AccentGreen,
        Theme::AccentPurple,
        Theme::AccentAmber,
        Theme::AccentRed
    };
    return palette[lane % 5];
}

void DagView::rebuild(const Repository& repo) {
    nodes_.clear();
    if (!repo.isInitialized()) {
        return;
    }

    auto commits = repo.dag().allReachableCommits();
    if (commits.empty()) {
        return;
    }

    // Sort commits newest-first by timestamp (and hash tie-breaker) so top row = newest
    std::sort(commits.begin(), commits.end(), [](const Commit& a, const Commit& b) {
        if (a.timestamp != b.timestamp) return a.timestamp > b.timestamp;
        return a.hash > b.hash;
    });

    // Map commitHash -> branches pointing to it
    HashTable<std::string, std::vector<std::string>> branchMap;
    const auto branches = repo.dag().listBranches();
    for (const auto& b : branches) {
        std::string tip = repo.dag().getBranchCommit(b);
        if (!tip.empty()) {
            auto* list = branchMap.get(tip);
            if (list) {
                list->push_back(b);
            } else {
                branchMap.insert(tip, std::vector<std::string>{b});
            }
        }
    }

    // Assign lane indices: follow main branch on lane 0, secondary branches on lanes 1, 2, ...
    HashTable<std::string, int> laneOf;
    std::string mainTip = repo.dag().getBranchCommit("main");
    if (!mainTip.empty()) {
        std::string curr = mainTip;
        while (!curr.empty() && !laneOf.contains(curr)) {
            laneOf.insert(curr, 0);
            try {
                Commit c = repo.dag().getCommit(curr);
                curr = c.parents.empty() ? "" : c.parents[0];
            } catch (...) {
                break;
            }
        }
    }

    int nextLane = 1;
    for (const auto& b : branches) {
        if (b == "main") continue;
        std::string curr = repo.dag().getBranchCommit(b);
        bool assignedAny = false;
        while (!curr.empty() && !laneOf.contains(curr)) {
            laneOf.insert(curr, nextLane);
            assignedAny = true;
            try {
                Commit c = repo.dag().getCommit(curr);
                curr = c.parents.empty() ? "" : c.parents[0];
            } catch (...) {
                break;
            }
        }
        if (assignedAny) ++nextLane;
    }

    const std::string headHash = repo.dag().headCommitHash();
    const float rowSpacing = 68.0f;
    const float colSpacing = 74.0f;

    for (std::size_t i = 0; i < commits.size(); ++i) {
        DagNodeVisual nv;
        nv.commit = commits[i];
        nv.lane = laneOf.getOrDefault(nv.commit.hash, 0);
        nv.worldPos = {
            static_cast<float>(nv.lane) * colSpacing,
            static_cast<float>(i) * rowSpacing
        };
        if (auto* blist = branchMap.get(nv.commit.hash)) {
            nv.branches = *blist;
        }
        nv.isHead = (nv.commit.hash == headHash);
        nodes_.push_back(std::move(nv));
    }
}

bool DagView::draw(
    Rectangle bounds,
    std::string& selectedCommitHash,
    const std::string& highlightedLcaHash
) {
    DrawRectangleRec(bounds, Theme::BgCanvas);
    DrawRectangleLinesEx(bounds, 1.0f, Theme::Border);

    // Header strip inside canvas
    Rectangle headerRect = { bounds.x, bounds.y, bounds.width, 32.0f };
    DrawRectangleRec(headerRect, Theme::BgPanel);
    DrawLineEx({ bounds.x, bounds.y + 32.0f }, { bounds.x + bounds.width, bounds.y + 32.0f }, 1.0f, Theme::Border);
    DrawText("COMMIT DAG VISUALIZER  (Drag to Pan | Scroll to Zoom | Click Node to Inspect)",
             static_cast<int>(bounds.x + 12), static_cast<int>(bounds.y + 9), 13, Theme::TextMuted);

    Rectangle canvasRect = { bounds.x, bounds.y + 32.0f, bounds.width, bounds.height - 32.0f };
    Vector2 mouse = GetMousePosition();
    bool mouseInCanvas = CheckCollisionPointRec(mouse, canvasRect);

    // Handle pan & zoom
    if (mouseInCanvas) {
        float wheel = GetMouseWheelMove();
        if (std::fabs(wheel) > 0.001f) {
            zoom_ = std::clamp(zoom_ + wheel * 0.1f, 0.55f, 1.8f);
        }
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            dragging_ = true;
            lastMouse_ = mouse;
        }
    }
    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        dragging_ = false;
    }
    if (dragging_ && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        Vector2 delta = { mouse.x - lastMouse_.x, mouse.y - lastMouse_.y };
        if (std::fabs(delta.x) > 0.1f || std::fabs(delta.y) > 0.1f) {
            panOffset_.x += delta.x;
            panOffset_.y += delta.y;
            lastMouse_ = mouse;
        }
    }

    BeginScissorMode(
        static_cast<int>(canvasRect.x + 1),
        static_cast<int>(canvasRect.y + 1),
        std::max(1, static_cast<int>(canvasRect.width - 2)),
        std::max(1, static_cast<int>(canvasRect.height - 2))
    );

    if (nodes_.empty()) {
        DrawText("No commits yet. Initialize a repo, stage files, and make your first commit!",
                 static_cast<int>(canvasRect.x + 28), static_cast<int>(canvasRect.y + 36), 16, Theme::TextMuted);
        EndScissorMode();
        return false;
    }

    // Map commitHash -> screen position for edge drawing
    HashTable<std::string, Vector2> posMap;
    for (const auto& nv : nodes_) {
        Vector2 screenPos = {
            canvasRect.x + panOffset_.x + nv.worldPos.x * zoom_,
            canvasRect.y + panOffset_.y + nv.worldPos.y * zoom_
        };
        posMap.insert(nv.commit.hash, screenPos);
    }

    // 1. Draw parent edges (including 2-parent merge curves)
    for (const auto& nv : nodes_) {
        const Vector2* fromPos = posMap.get(nv.commit.hash);
        if (!fromPos) continue;
        for (std::size_t pIdx = 0; pIdx < nv.commit.parents.size(); ++pIdx) {
            const Vector2* toPos = posMap.get(nv.commit.parents[pIdx]);
            if (!toPos) continue;

            Color edgeColor = (pIdx == 0) ? laneColor(nv.lane) : Theme::AccentPurple;
            edgeColor.a = 190;

            if (std::fabs(fromPos->x - toPos->x) < 2.0f) {
                DrawLineEx(*fromPos, *toPos, 2.5f * zoom_, edgeColor);
            } else {
                // Smooth cubic-style 2-segment curve for branch/merge edges
                Vector2 mid = { toPos->x, (fromPos->y + toPos->y) * 0.5f };
                DrawLineBezier(*fromPos, mid, 2.5f * zoom_, edgeColor);
                DrawLineBezier(mid, *toPos, 2.5f * zoom_, edgeColor);
            }
        }
    }

    // 2. Draw commit nodes, badges, and commit messages
    bool selectionChanged = false;
    const float radius = 12.0f * zoom_;

    for (const auto& nv : nodes_) {
        const Vector2* posPtr = posMap.get(nv.commit.hash);
        if (!posPtr) continue;
        Vector2 pos = *posPtr;

        bool isSelected = (nv.commit.hash == selectedCommitHash);
        bool isLca = (!highlightedLcaHash.empty() && nv.commit.hash == highlightedLcaHash);
        Color nodeColor = laneColor(nv.lane);

        // Selection or LCA outer ring
        if (isLca) {
            DrawCircleLinesV(pos, radius + 6.0f, Theme::AccentAmber);
            DrawCircleLinesV(pos, radius + 5.0f, Theme::AccentAmber);
        }
        if (isSelected) {
            DrawCircleV(pos, radius + 4.0f, { 88, 166, 255, 80 });
        }

        DrawCircleV(pos, radius, nodeColor);
        DrawCircleLinesV(pos, radius, Theme::BgCanvas);

        // Inner dot for 2-parent merge commits
        if (nv.commit.parents.size() >= 2) {
            DrawCircleV(pos, radius * 0.42f, Theme::BgCanvas);
        }

        // Click detection on node or label row
        Rectangle hitRect = { pos.x - radius - 4.0f, pos.y - radius - 4.0f, 340.0f, radius * 2.0f + 8.0f };
        if (mouseInCanvas && IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
            CheckCollisionPointRec(mouse, hitRect)) {
            selectedCommitHash = nv.commit.hash;
            selectionChanged = true;
        }

        // Draw short hash + badges + commit message to the right of the node
        float cursorX = pos.x + radius + 12.0f;
        float textY = pos.y - 8.0f;

        std::string sh = shortHash(nv.commit.hash, 8);
        DrawText(sh.c_str(), static_cast<int>(cursorX), static_cast<int>(textY), 14, Theme::AccentBlue);
        cursorX += static_cast<float>(MeasureText(sh.c_str(), 14) + 10);

        if (nv.isHead) {
            drawBadge(cursorX, pos.y - 10.0f, "HEAD", Theme::AccentGreen);
            cursorX += static_cast<float>(MeasureText("HEAD", 12) + 18);
        }
        for (const auto& b : nv.branches) {
            drawBadge(cursorX, pos.y - 10.0f, b, Theme::AccentBlue);
            cursorX += static_cast<float>(MeasureText(b.c_str(), 12) + 18);
        }
        if (isLca) {
            drawBadge(cursorX, pos.y - 10.0f, "LCA", Theme::AccentAmber);
            cursorX += static_cast<float>(MeasureText("LCA", 12) + 18);
        }

        std::string msg = truncateText(nv.commit.message, 42);
        DrawText(msg.c_str(), static_cast<int>(cursorX), static_cast<int>(textY), 14,
                 isSelected ? Theme::TextPrimary : Theme::TextMuted);
    }

    EndScissorMode();
    return selectionChanged;
}

} // namespace minigit::gui
