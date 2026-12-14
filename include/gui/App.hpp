#ifndef MINIGIT_GUI_APP_HPP
#define MINIGIT_GUI_APP_HPP

#include "core/Repository.hpp"
#include "gui/DagView.hpp"
#include "gui/InspectorView.hpp"

#include <memory>
#include <string>
#include <vector>

namespace minigit::gui {

/**
 * Main Raylib desktop application ("MiniGit Studio").
 * Wires Repository, DagView, Sidebar (staging/commit), Right Panel (details/branches/merge),
 * and InspectorView (LCS Diff + Merkle Tree) together into a cohesive visual VCS.
 */
class App {
private:
    std::string repoPathInput_;
    bool repoPathFocused_ = false;

    std::string commitMsgInput_;
    bool commitMsgFocused_ = false;

    std::string newBranchInput_;
    bool newBranchFocused_ = false;

    std::string newTagInput_;
    bool newTagFocused_ = false;

    std::string dagSearchInput_;
    bool dagSearchFocused_ = false;

    std::unique_ptr<Repository> repo_;
    StatusReport status_;
    std::vector<std::string> branches_;
    std::size_t stashCount_ = 0;

    std::string selectedCommitHash_;
    std::string highlightedLcaHash_;

    std::string toastMessage_ = "Welcome to MiniGit Studio! Click 'Demo Repo' for an instant interactive walkthrough.";
    Color toastColor_ = { 88, 166, 255, 255 };

    float leftScrollY_ = 0.0f;

    DagView dagView_;
    InspectorView inspectorView_;

    void setToast(const std::string& msg, Color color);
    void openRepo(const std::string& path);
    void refreshState();
    void loadSelectedCommitMerkle();
    void createDemoRepository();

    void drawTopBar(int screenW);
    void drawLeftSidebar(Rectangle bounds);
    void drawRightPanel(Rectangle bounds);
    void drawStatusBar(int screenW, int screenH);

public:
    explicit App(const std::string& initialRepoPath);
    void run();
};

} // namespace minigit::gui

#endif // MINIGIT_GUI_APP_HPP
