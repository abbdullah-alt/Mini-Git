#ifndef MINIGIT_GUI_INSPECTORVIEW_HPP
#define MINIGIT_GUI_INSPECTORVIEW_HPP

#include "core/Diff.hpp"
#include "ds/MerkleTree.hpp"
#include "raylib.h"

#include <memory>
#include <string>
#include <vector>

namespace minigit::gui {

struct MerkleFlatRow {
    int depth = 0;
    bool isDirectory = false;
    std::string name;
    std::string hash;
};

/**
 * Bottom inspector panel with two tabs:
 *  - Tab 0: Color-coded LCS Diff Viewer (+ green / - red with line numbers)
 *  - Tab 1: Merkle Tree Hash Inspector (directory/file hierarchy & SHA-256 hashes)
 */
class InspectorView {
private:
    int activeTab_ = 0; // 0 = LCS Diff, 1 = Merkle Tree
    float scrollY_ = 0.0f;

    FileDiff currentDiff_;
    bool hasDiff_ = false;

    std::string merkleCommitLabel_;
    std::vector<MerkleFlatRow> merkleRows_;

    void flattenTreeForDisplay(const TreeNode& node, int depth);

public:
    void setActiveTab(int tab) {
        if (activeTab_ != tab) {
            activeTab_ = tab;
            scrollY_ = 0.0f;
        }
    }

    void setDiff(const FileDiff& diff);
    void clearDiff();

    void setMerkleTree(const std::string& commitLabel, const TreeNode* root);
    void clearMerkleTree();

    void draw(Rectangle bounds);
};

} // namespace minigit::gui

#endif // MINIGIT_GUI_INSPECTORVIEW_HPP
