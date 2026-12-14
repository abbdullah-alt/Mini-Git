#ifndef MINIGIT_GUI_DAGVIEW_HPP
#define MINIGIT_GUI_DAGVIEW_HPP

#include "core/Repository.hpp"
#include "raylib.h"

#include <string>
#include <vector>

namespace minigit::gui {

struct DagNodeVisual {
    Commit commit;
    Vector2 worldPos; // Layout position in canvas space
    int lane = 0;
    std::vector<std::string> branches;
    std::vector<std::string> tags;
    bool isHead = false;
};

/**
 * Interactive pan/zoom Commit DAG visualizer.
 * Renders commits, parent/merge edges, branch pills, HEAD badge,
 * and an amber highlight ring on the LCA node after merges.
 */
class DagView {
private:
    std::vector<DagNodeVisual> nodes_;
    Vector2 panOffset_ = { 60.0f, 55.0f };
    float zoom_ = 1.0f;
    bool dragging_ = false;
    Vector2 lastMouse_ = { 0.0f, 0.0f };

    Color laneColor(int lane) const;

public:
    /** Recomputes layered Commit DAG layout from the repository's CommitDAG. */
    void rebuild(const Repository& repo);

    /**
     * Renders the Commit DAG inside `bounds` and handles pan/zoom/click.
     * Updates `selectedCommitHash` if the user clicks a node; returns true on selection change.
     */
    bool draw(
        Rectangle bounds,
        std::string& selectedCommitHash,
        const std::string& highlightedLcaHash,
        std::string& searchQuery,
        bool& searchFocused
    );

    void resetView() {
        panOffset_ = { 60.0f, 55.0f };
        zoom_ = 1.0f;
    }

    std::size_t commitCount() const { return nodes_.size(); }
};

} // namespace minigit::gui

#endif // MINIGIT_GUI_DAGVIEW_HPP
