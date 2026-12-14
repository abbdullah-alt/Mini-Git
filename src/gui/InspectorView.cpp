#include "gui/InspectorView.hpp"
#include "core/Hash.hpp"
#include "gui/Theme.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace minigit::gui {

void InspectorView::setDiff(const FileDiff& diff) {
    currentDiff_ = diff;
    hasDiff_ = true;
    activeTab_ = 0;
    scrollY_ = 0.0f;
}

void InspectorView::clearDiff() {
    currentDiff_ = FileDiff{};
    hasDiff_ = false;
}

void InspectorView::flattenTreeForDisplay(const TreeNode& node, int depth) {
    merkleRows_.push_back({ depth, node.isDirectory, node.name, node.hash });
    for (const auto& child : node.children) {
        flattenTreeForDisplay(*child, depth + 1);
    }
}

void InspectorView::setMerkleTree(const std::string& commitLabel, const TreeNode* root) {
    merkleCommitLabel_ = commitLabel;
    merkleRows_.clear();
    if (root != nullptr) {
        flattenTreeForDisplay(*root, 0);
    }
    scrollY_ = 0.0f;
}

void InspectorView::clearMerkleTree() {
    merkleCommitLabel_.clear();
    merkleRows_.clear();
}

void InspectorView::draw(Rectangle bounds) {
    drawCard(bounds, Theme::BgCard);

    // Tab Header Bar inside floating card
    if (drawButton({ bounds.x + 14.0f, bounds.y + 8.0f, 160.0f, 30.0f },
                   "LCS Diff Viewer",
                   activeTab_ == 0 ? Theme::BtnBlue : Theme::BtnSecondary,
                   activeTab_ == 0 ? Theme::BtnBlueHov : Theme::BtnSecondaryHv, 14.5f)) {
        setActiveTab(0);
    }
    if (drawButton({ bounds.x + 184.0f, bounds.y + 8.0f, 200.0f, 30.0f },
                   "Merkle Tree Inspector",
                   activeTab_ == 1 ? Theme::BtnBlue : Theme::BtnSecondary,
                   activeTab_ == 1 ? Theme::BtnBlueHov : Theme::BtnSecondaryHv, 14.5f)) {
        setActiveTab(1);
    }

    if (activeTab_ == 0 && hasDiff_) {
        std::string info = currentDiff_.path + "   (+" + std::to_string(currentDiff_.additions) +
                           " / -" + std::to_string(currentDiff_.deletions) + ")";
        drawMonoText(info, bounds.x + 404.0f, bounds.y + 15.0f, 14.5f, Theme::TextPrimary);
    } else if (activeTab_ == 1 && !merkleCommitLabel_.empty()) {
        std::string info = "Snapshot: " + merkleCommitLabel_ + "  (" + std::to_string(merkleRows_.size()) + " nodes)";
        drawUiText(info, bounds.x + 404.0f, bounds.y + 15.0f, 14.5f, Theme::TextPrimary);
    }

    DrawLineEx({ bounds.x + 14.0f, bounds.y + 45.0f }, { bounds.x + bounds.width - 14.0f, bounds.y + 45.0f }, 1.0f, Theme::Border);

    Rectangle contentRect = { bounds.x + 8.0f, bounds.y + 48.0f, bounds.width - 16.0f, bounds.height - 54.0f };
    if (CheckCollisionPointRec(GetMousePosition(), contentRect)) {
        float wheel = GetMouseWheelMove();
        if (std::fabs(wheel) > 0.001f) {
            scrollY_ -= wheel * 30.0f;
            if (scrollY_ < 0.0f) scrollY_ = 0.0f;
        }
    }

    BeginScissorMode(
        static_cast<int>(contentRect.x),
        static_cast<int>(contentRect.y),
        std::max(1, static_cast<int>(contentRect.width)),
        std::max(1, static_cast<int>(contentRect.height))
    );

    const float rowH = 26.0f;

    if (activeTab_ == 0) {
        if (!hasDiff_) {
            drawUiText("Click any Modified file in the left sidebar to view its Dynamic Programming LCS diff.",
                       contentRect.x + 12.0f, contentRect.y + 14.0f, 15.5f, Theme::TextMuted);
        } else {
            float maxScroll = std::max(0.0f, static_cast<float>(currentDiff_.lines.size()) * rowH - contentRect.height + 16.0f);
            if (scrollY_ > maxScroll) scrollY_ = maxScroll;

            float y = contentRect.y + 4.0f - scrollY_;
            for (const auto& line : currentDiff_.lines) {
                if (y + rowH >= contentRect.y && y <= contentRect.y + contentRect.height) {
                    Color rowBg = Theme::BgCard;
                    Color textCol = Theme::TextPrimary;
                    const char* prefix = " ";
                    if (line.op == DiffOp::Added) {
                        rowBg = Theme::DiffAddBg;
                        textCol = Theme::AccentGreen;
                        prefix = "+";
                    } else if (line.op == DiffOp::Removed) {
                        rowBg = Theme::DiffDelBg;
                        textCol = Theme::AccentRed;
                        prefix = "-";
                    }
                    if (line.op != DiffOp::Equal) {
                        DrawRectangleRounded({ contentRect.x + 4.0f, y, contentRect.width - 8.0f, rowH - 2.0f }, 0.25f, 6, rowBg);
                    }

                    char numBuf[32];
                    if (line.oldLineNo > 0 && line.newLineNo > 0) {
                        std::snprintf(numBuf, sizeof(numBuf), "%4d  %4d", line.oldLineNo, line.newLineNo);
                    } else if (line.oldLineNo > 0) {
                        std::snprintf(numBuf, sizeof(numBuf), "%4d      ", line.oldLineNo);
                    } else {
                        std::snprintf(numBuf, sizeof(numBuf), "      %4d", line.newLineNo);
                    }

                    drawMonoText(numBuf, contentRect.x + 14.0f, y + 4.0f, 14.5f, Theme::TextMuted);
                    drawMonoText(prefix, contentRect.x + 114.0f, y + 4.0f, 15.0f, textCol);
                    drawMonoText(line.text, contentRect.x + 134.0f, y + 4.0f, 15.0f, textCol);
                }
                y += rowH;
            }
        }
    } else {
        if (merkleRows_.empty()) {
            drawUiText("Click any Commit node in the Commit Graph to inspect its N-ary Merkle Tree SHA-256 hashes.",
                       contentRect.x + 12.0f, contentRect.y + 14.0f, 15.5f, Theme::TextMuted);
        } else {
            float maxScroll = std::max(0.0f, static_cast<float>(merkleRows_.size()) * rowH - contentRect.height + 16.0f);
            if (scrollY_ > maxScroll) scrollY_ = maxScroll;

            float y = contentRect.y + 4.0f - scrollY_;
            for (const auto& row : merkleRows_) {
                if (y + rowH >= contentRect.y && y <= contentRect.y + contentRect.height) {
                    float indent = 14.0f + static_cast<float>(row.depth) * 26.0f;
                    std::string tag = row.isDirectory ? "DIR" : "BLOB";
                    Color tagCol = row.isDirectory ? Theme::AccentBlue : Theme::AccentGreen;

                    drawBadge(contentRect.x + indent, y + 2.0f, tag, tagCol);
                    drawUiText(row.name, contentRect.x + indent + 58.0f, y + 4.0f, 15.5f, Theme::TextPrimary);

                    std::string hashStr = "SHA-256  " + shortHash(row.hash, 20) + "...";
                    drawMonoText(hashStr, contentRect.x + 430.0f, y + 5.0f, 14.5f, Theme::TextMuted);
                }
                y += rowH;
            }
        }
    }

    EndScissorMode();
}

} // namespace minigit::gui
