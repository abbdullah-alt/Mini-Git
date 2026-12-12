#ifndef MINIGIT_CORE_DIFF_HPP
#define MINIGIT_CORE_DIFF_HPP

#include <string>
#include <vector>

namespace minigit {

enum class DiffOp {
    Equal,
    Added,
    Removed
};

struct DiffLine {
    DiffOp op;
    int oldLineNo = 0; // 1-based line number in old file (0 if Added)
    int newLineNo = 0; // 1-based line number in new file (0 if Removed)
    std::string text;
};

struct FileDiff {
    std::string path;
    std::vector<DiffLine> lines;
    int additions = 0;
    int deletions = 0;

    bool hasChanges() const { return additions > 0 || deletions > 0; }
};

/**
 * Line-by-line file comparison powered by Dynamic Programming
 * Longest Common Subsequence (LCS) — Time: O(m * n), Space: O(m * n).
 */
class Diff {
public:
    static std::vector<std::string> splitLines(const std::string& text);

    /** Computes line-by-line diff between `oldText` and `newText` using LCS DP. */
    static FileDiff compute(
        const std::string& path,
        const std::string& oldText,
        const std::string& newText
    );

    /** Formats a FileDiff into human-readable CLI output with +/- prefixes. */
    static std::string formatUnified(const FileDiff& diff);
};

} // namespace minigit

#endif // MINIGIT_CORE_DIFF_HPP
