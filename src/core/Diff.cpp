#include "core/Diff.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace minigit {

std::vector<std::string> Diff::splitLines(const std::string& text) {
    std::vector<std::string> lines;
    if (text.empty()) {
        return lines;
    }
    std::istringstream iss(text);
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }
    return lines;
}

FileDiff Diff::compute(
    const std::string& path,
    const std::string& oldText,
    const std::string& newText
) {
    FileDiff result;
    result.path = path;

    const auto a = splitLines(oldText);
    const auto b = splitLines(newText);
    const std::size_t m = a.size();
    const std::size_t n = b.size();

    // Build LCS Dynamic Programming table: dp[i][j] = LCS length of a[i..m-1] and b[j..n-1]
    // Using bottom-up suffix DP makes forward reconstruction super clean and natural.
    std::vector<std::vector<int>> dp(m + 1, std::vector<int>(n + 1, 0));
    for (std::size_t i = m; i > 0; --i) {
        for (std::size_t j = n; j > 0; --j) {
            if (a[i - 1] == b[j - 1]) {
                dp[i - 1][j - 1] = 1 + dp[i][j];
            } else {
                dp[i - 1][j - 1] = std::max(dp[i][j - 1], dp[i - 1][j]);
            }
        }
    }

    // Walk forward through the DP table to emit Equal, Removed, and Added lines
    std::size_t i = 0;
    std::size_t j = 0;
    while (i < m && j < n) {
        if (a[i] == b[j]) {
            result.lines.push_back({DiffOp::Equal, static_cast<int>(i + 1), static_cast<int>(j + 1), a[i]});
            ++i;
            ++j;
        } else if (dp[i + 1][j] >= dp[i][j + 1]) {
            result.lines.push_back({DiffOp::Removed, static_cast<int>(i + 1), 0, a[i]});
            ++result.deletions;
            ++i;
        } else {
            result.lines.push_back({DiffOp::Added, 0, static_cast<int>(j + 1), b[j]});
            ++result.additions;
            ++j;
        }
    }
    while (i < m) {
        result.lines.push_back({DiffOp::Removed, static_cast<int>(i + 1), 0, a[i]});
        ++result.deletions;
        ++i;
    }
    while (j < n) {
        result.lines.push_back({DiffOp::Added, 0, static_cast<int>(j + 1), b[j]});
        ++result.additions;
        ++j;
    }

    return result;
}

std::string Diff::formatUnified(const FileDiff& diff) {
    std::ostringstream oss;
    oss << "--- a/" << diff.path << "\n"
        << "+++ b/" << diff.path << "\n"
        << "@@ +" << diff.additions << " / -" << diff.deletions << " @@\n";

    for (const auto& line : diff.lines) {
        char prefix = ' ';
        if (line.op == DiffOp::Added) prefix = '+';
        else if (line.op == DiffOp::Removed) prefix = '-';

        oss << prefix << " ";
        if (line.oldLineNo > 0) oss << std::setw(4) << line.oldLineNo;
        else oss << "    ";
        oss << " ";
        if (line.newLineNo > 0) oss << std::setw(4) << line.newLineNo;
        else oss << "    ";
        oss << " | " << line.text << "\n";
    }
    return oss.str();
}

} // namespace minigit
