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

    std::sort(commits.begin(), commits.end(), [](const Commit& a, const Commit& b) {
        if (a.timestamp != b.timestamp) return a.timestamp > b.timestamp;
        return a.hash > b.hash;
    });

    HashTable<std::string, std::vector<std::string>> branchMap;
    const auto branches = repo.dag().listBranches();
    for (const auto& b : branches) {
        std::string tip = repo.dag().getBranchCommit(b);
        if (!tip.empty()) {
            auto* list = branchMap.get(tip);
            if (list) list->push_back(b);
            else branchMap.insert(tip, std::vector<std::string>{b});
        }
    }

    HashTable<std::string, int> laneOf;
    std::string mainTip = repo.dag().getBranchCommit("main");
    if (!mainTip.empty()) {
        std::string curr = mainTip;
        while (!curr.empty() && !laneOf.contains(curr)) {
            laneOf.insert(curr, 0);
            try {
                Commit c = repo.dag().getCommit(curr);
                curr = c.parents.empty() ? "" : c.parents[0];
            } catch (...) { break; }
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
            } catch (...) { break; }
        }
        if (assignedAny) ++nextLane;
    }

    const std::string headHash = repo.dag().headCommitHash();
    const float rowSpacing = 78.0f;
    const float colSpacing = 82.0f;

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
    drawCard(bounds, Theme::BgCard);

    // Soft Card Header
    drawUiBold("Commit Graph (DAG)", bounds.x + 18.0f, bounds.y + 12.0f, 16.0f, Theme::TextPrimary);
    drawUiText("Drag to pan  |  Scroll to zoom  |  Click any commit to inspect",
               bounds.x + 185.0f, bounds.y + 14.0f, 13.5f, Theme::TextMuted);
    DrawLineEx({ bounds.x + 14.0f, bounds.y + 40.0f }, { bounds.x + bounds.width - 14.0f, bounds.y + 40.0f }, 1.0f, Theme::Border);

    Rectangle canvasRect = { bounds.x + 4.0f, bounds.y + 42.0f, bounds.width - 8.0f, bounds.height - 46.0f };
    Vector2 mouse = GetMousePosition();
    bool mouseInCanvas = CheckCollisionPointRec(mouse, canvasRect);

    if (mouseInCanvas) {
        float wheel = GetMouseWheelMove();
        if (std::fabs(wheel) > 0.001f) {
            zoom_ = std::clamp(zoom_ + wheel * 0.1f, 0.6f, 1.7f);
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
        static_cast<int>(canvasRect.x),
        static_cast<int>(canvasRect.y),
        std::max(1, static_cast<int>(canvasRect.width)),
        std::max(1, static_cast<int>(canvasRect.height))
    );

    // Subtle dot grid so the canvas feels like a modern graph editor
    const int gridStep = 28;
    for (int gx = static_cast<int>(canvasRect.x) + 14; gx < static_cast<int>(canvasRect.x + canvasRect.width); gx += gridStep) {
        for (int gy = static_cast<int>(canvasRect.y) + 14; gy < static_cast<int>(canvasRect.y + canvasRect.height); gy += gridStep) {
            DrawPixel(gx, gy, { 42, 54, 72, 160 });
        }
    }

    if (nodes_.empty()) {
        drawUiText("No commits yet. Click 'Demo Repo' in the top bar for an instant interactive repo!",
                   canvasRect.x + 28.0f, canvasRect.y + 36.0f, 16.0f, Theme::TextMuted);
        EndScissorMode();
        return false;
    }

    HashTable<std::string, Vector2> posMap;
    for (const auto& nv : nodes_) {
        Vector2 screenPos = {
            canvasRect.x + panOffset_.x + nv.worldPos.x * zoom_,
            canvasRect.y + panOffset_.y + nv.worldPos.y * zoom_
        };
        posMap.insert(nv.commit.hash, screenPos);
    }

    // 1. Parent & merge edges
    for (const auto& nv : nodes_) {
        const Vector2* fromPos = posMap.get(nv.commit.hash);
        if (!fromPos) continue;
        for (std::size_t pIdx = 0; pIdx < nv.commit.parents.size(); ++pIdx) {
            const Vector2* toPos = posMap.get(nv.commit.parents[pIdx]);
            if (!toPos) continue;

            Color edgeColor = (pIdx == 0) ? laneColor(nv.lane) : Theme::AccentPurple;
            edgeColor.a = 185;

            if (std::fabs(fromPos->x - toPos->x) < 2.0f) {
                DrawLineEx(*fromPos, *toPos, 3.0f * zoom_, edgeColor);
            } else {
                Vector2 mid = { toPos->x, (fromPos->y + toPos->y) * 0.5f };
                DrawLineBezier(*fromPos, mid, 3.0f * zoom_, edgeColor);
                DrawLineBezier(mid, *toPos, 3.0f * zoom_, edgeColor);
            }
        }
    }

    // 2. Commit nodes + soft floating pill labels
    bool selectionChanged = false;
    const float radius = 13.0f * zoom_;

    for (const auto& nv : nodes_) {
        const Vector2* posPtr = posMap.get(nv.commit.hash);
        if (!posPtr) continue;
        Vector2 pos = *posPtr;

        bool isSelected = (nv.commit.hash == selectedCommitHash);
        bool isLca = (!highlightedLcaHash.empty() && nv.commit.hash == highlightedLcaHash);
        Color nodeColor = laneColor(nv.lane);

        Rectangle rowPill = { pos.x + radius + 10.0f, pos.y - 20.0f, 430.0f, 40.0f };
        bool rowHovered = mouseInCanvas && CheckCollisionPointRec(mouse, { pos.x - radius - 6.0f, pos.y - 20.0f, 460.0f, 40.0f });

        if (isSelected || rowHovered) {
            DrawRectangleRounded(rowPill, 0.35f, 8, isSelected ? Theme::BgCardAlt : Color{ 27, 35, 48, 130 });
            if (isSelected) {
                DrawRectangleRoundedLinesEx(rowPill, 0.35f, 8, 1.0f, Theme::BorderFocus);
            }
        }

        if (isLca) {
            DrawCircleV(pos, radius + 8.0f, { 251, 191, 36, 50 });
            DrawCircleLinesV(pos, radius + 6.0f, Theme::AccentAmber);
        }
        if (isSelected) {
            DrawCircleV(pos, radius + 5.0f, { 96, 165, 250, 75 });
        }

        DrawCircleV(pos, radius, nodeColor);
        DrawCircleLinesV(pos, radius, Theme::BgCard);

        if (nv.commit.parents.size() >= 2) {
            DrawCircleV(pos, radius * 0.44f, Theme::BgCard);
        }

        if (rowHovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            selectedCommitHash = nv.commit.hash;
            selectionChanged = true;
        }

        // Smooth Consolas hash + pills + Segoe UI commit message
        float cursorX = pos.x + radius + 20.0f;
        std::string sh = shortHash(nv.commit.hash, 8);
        drawMonoText(sh, cursorX, pos.y - 8.5f, 15.0f, Theme::AccentBlue);
        cursorX += measureMonoText(sh, 15.0f) + 12.0f;

        if (nv.isHead) {
            cursorX += drawBadge(cursorX, pos.y - 11.0f, "HEAD", Theme::AccentGreen) + 8.0f;
        }
        for (const auto& b : nv.branches) {
            cursorX += drawBadge(cursorX, pos.y - 11.0f, b, Theme::AccentBlue) + 8.0f;
        }
        if (isLca) {
            cursorX += drawBadge(cursorX, pos.y - 11.0f, "LCA", Theme::AccentAmber) + 8.0f;
        }

        std::string msg = truncateText(nv.commit.message, 38);
        drawUiText(msg, cursorX, pos.y - 8.5f, 15.5f, isSelected ? Theme::TextPrimary : Theme::TextMuted);
    }

    EndScissorMode();
    return selectionChanged;
}

} // namespace minigit::gui
