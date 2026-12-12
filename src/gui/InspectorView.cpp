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
    DrawRectangleRec(bounds, Theme::BgPanel);
    DrawRectangleLinesEx(bounds, 1.0f, Theme::Border);

    // Tab Header Bar
    Rectangle header = { bounds.x, bounds.y, bounds.width, 34.0f };
    DrawRectangleRec(header, Theme::BgPanelAlt);
    DrawLineEx({ bounds.x, bounds.y + 34.0f }, { bounds.x + bounds.width, bounds.y + 34.0f }, 1.0f, Theme::Border);

    if (drawButton({ bounds.x + 10.0f, bounds.y + 4.0f, 155.0f, 26.0f },
                   "LCS Diff Viewer",
                   activeTab_ == 0 ? Theme::BtnBlue : Theme::BtnSecondary,
                   activeTab_ == 0 ? Theme::BtnBlueHov : Theme::BtnSecondaryHv, 13)) {
        setActiveTab(0);
    }
    if (drawButton({ bounds.x + 173.0f, bounds.y + 4.0f, 195.0f, 26.0f },
                   "Merkle Tree Inspector",
                   activeTab_ == 1 ? Theme::BtnBlue : Theme::BtnSecondary,
                   activeTab_ == 1 ? Theme::BtnBlueHov : Theme::BtnSecondaryHv, 13)) {
        setActiveTab(1);
    }

    if (activeTab_ == 0 && hasDiff_) {
        std::string info = currentDiff_.path + "   (+" + std::to_string(currentDiff_.additions) +
                           " / -" + std::to_string(currentDiff_.deletions) + ")";
        DrawText(info.c_str(), static_cast<int>(bounds.x + 388.0f), static_cast<int>(bounds.y + 10.0f), 14, Theme::TextPrimary);
    } else if (activeTab_ == 1 && !merkleCommitLabel_.empty()) {
        std::string info = "Snapshot: " + merkleCommitLabel_ + "  (" + std::to_string(merkleRows_.size()) + " nodes)";
        DrawText(info.c_str(), static_cast<int>(bounds.x + 388.0f), static_cast<int>(bounds.y + 10.0f), 14, Theme::TextPrimary);
    }

    Rectangle contentRect = { bounds.x + 1.0f, bounds.y + 35.0f, bounds.width - 2.0f, bounds.height - 36.0f };
    if (CheckCollisionPointRec(GetMousePosition(), contentRect)) {
        float wheel = GetMouseWheelMove();
        if (std::fabs(wheel) > 0.001f) {
            scrollY_ -= wheel * 28.0f;
            if (scrollY_ < 0.0f) scrollY_ = 0.0f;
        }
    }

    BeginScissorMode(
        static_cast<int>(contentRect.x),
        static_cast<int>(contentRect.y),
        std::max(1, static_cast<int>(contentRect.width)),
        std::max(1, static_cast<int>(contentRect.height))
    );

    const float rowH = 21.0f;

    if (activeTab_ == 0) {
        if (!hasDiff_) {
            DrawText("Click any Modified file in the left sidebar to view its Dynamic Programming LCS diff.",
                     static_cast<int>(contentRect.x + 16), static_cast<int>(contentRect.y + 18), 14, Theme::TextMuted);
        } else {
            float maxScroll = std::max(0.0f, static_cast<float>(currentDiff_.lines.size()) * rowH - contentRect.height + 16.0f);
            if (scrollY_ > maxScroll) scrollY_ = maxScroll;

            float y = contentRect.y + 6.0f - scrollY_;
            for (const auto& line : currentDiff_.lines) {
                if (y + rowH >= contentRect.y && y <= contentRect.y + contentRect.height) {
                    Color rowBg = Theme::BgPanel;
                    Color textCol = Theme::TextPrimary;
                    char prefix = ' ';
                    if (line.op == DiffOp::Added) {
                        rowBg = Theme::DiffAddBg;
                        textCol = Theme::AccentGreen;
                        prefix = '+';
                    } else if (line.op == DiffOp::Removed) {
                        rowBg = Theme::DiffDelBg;
                        textCol = Theme::AccentRed;
                        prefix = '-';
                    }
                    DrawRectangle(static_cast<int>(contentRect.x), static_cast<int>(y),
                                  static_cast<int>(contentRect.width), static_cast<int>(rowH), rowBg);

                    char numBuf[32];
                    if (line.oldLineNo > 0 && line.newLineNo > 0) {
                        std::snprintf(numBuf, sizeof(numBuf), "%4d %4d", line.oldLineNo, line.newLineNo);
                    } else if (line.oldLineNo > 0) {
                        std::snprintf(numBuf, sizeof(numBuf), "%4d     ", line.oldLineNo);
                    } else {
                        std::snprintf(numBuf, sizeof(numBuf), "     %4d", line.newLineNo);
                    }

                    DrawText(numBuf, static_cast<int>(contentRect.x + 10), static_cast<int>(y + 3), 13, Theme::TextMuted);
                    char prefStr[2] = { prefix, '\0' };
                    DrawText(prefStr, static_cast<int>(contentRect.x + 96), static_cast<int>(y + 3), 14, textCol);
                    DrawText(line.text.c_str(), static_cast<int>(contentRect.x + 114), static_cast<int>(y + 3), 14, textCol);
                }
                y += rowH;
            }
        }
    } else {
        if (merkleRows_.empty()) {
            DrawText("Click any Commit node in the DAG canvas to inspect its N-ary Merkle Tree hashes.",
                     static_cast<int>(contentRect.x + 16), static_cast<int>(contentRect.y + 18), 14, Theme::TextMuted);
        } else {
            float maxScroll = std::max(0.0f, static_cast<float>(merkleRows_.size()) * rowH - contentRect.height + 16.0f);
            if (scrollY_ > maxScroll) scrollY_ = maxScroll;

            float y = contentRect.y + 6.0f - scrollY_;
            for (const auto& row : merkleRows_) {
                if (y + rowH >= contentRect.y && y <= contentRect.y + contentRect.height) {
                    float indent = 16.0f + static_cast<float>(row.depth) * 22.0f;
                    std::string tag = row.isDirectory ? "[DIR]  " : "[BLOB] ";
                    Color tagCol = row.isDirectory ? Theme::AccentBlue : Theme::AccentGreen;

                    DrawText(tag.c_str(), static_cast<int>(contentRect.x + indent), static_cast<int>(y + 3), 13, tagCol);
                    DrawText(row.name.c_str(), static_cast<int>(contentRect.x + indent + 54), static_cast<int>(y + 3), 14, Theme::TextPrimary);

                    std::string hashStr = "SHA-256: " + shortHash(row.hash, 16) + "...";
                    DrawText(hashStr.c_str(), static_cast<int>(contentRect.x + 420), static_cast<int>(y + 3), 13, Theme::TextMuted);
                }
                y += rowH;
            }
        }
    }

    EndScissorMode();
}

} // namespace minigit::gui
