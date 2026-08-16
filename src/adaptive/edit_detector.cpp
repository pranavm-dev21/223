#include "edit_detector.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace flowdictate::adaptive {
namespace {

std::string lowercase(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

std::string trim(const std::string& value)
{
    const auto begin = value.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return {};
    }
    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

bool isWhitespaceOnly(const std::string& value)
{
    return value.find_first_not_of(" \t\r\n") == std::string::npos;
}

std::vector<std::string> splitWords(const std::string& text)
{
    std::istringstream stream(text);
    std::vector<std::string> tokens;
    std::string token;
    while (stream >> token) {
        token = trim(token);
        if (!token.empty()) {
            tokens.push_back(lowercase(token));
        }
    }
    return tokens;
}

bool isTrivialWordChange(const std::string& a, const std::string& b)
{
    if (a.empty() || b.empty()) {
        return false;
    }
    const std::string left = lowercase(trim(a));
    const std::string right = lowercase(trim(b));
    if (left == right) {
        return true;
    }
    if (left.size() == 1 && right.size() == 1) {
        return true;
    }
    return std::abs(static_cast<int>(left.size()) - static_cast<int>(right.size())) <= 1 &&
           (left.find(right) != std::string::npos || right.find(left) != std::string::npos);
}

} // namespace

std::vector<TextDiff> EditDetector::computeDiff(const std::string& original, const std::string& modified)
{
    if (original == modified) {
        return {};
    }

    const std::string a = trim(original);
    const std::string b = trim(modified);
    if (a.empty() && b.empty()) {
        return {};
    }

    std::vector<std::vector<int>> dp(a.size() + 1, std::vector<int>(b.size() + 1, 0));
    for (std::size_t i = 0; i <= a.size(); ++i) {
        dp[i][0] = static_cast<int>(i);
    }
    for (std::size_t j = 0; j <= b.size(); ++j) {
        dp[0][j] = static_cast<int>(j);
    }

    for (std::size_t i = 1; i <= a.size(); ++i) {
        for (std::size_t j = 1; j <= b.size(); ++j) {
            const int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            dp[i][j] = std::min({
                dp[i - 1][j] + 1,
                dp[i][j - 1] + 1,
                dp[i - 1][j - 1] + cost
            });
        }
    }

    std::vector<TextDiff> diffs;
    std::size_t i = a.size();
    std::size_t j = b.size();

    while (i > 0 || j > 0) {
        if (i > 0 && j > 0 && a[i - 1] == b[j - 1]) {
            --i;
            --j;
            continue;
        }

        if (j > 0 && (i == 0 || dp[i][j - 1] <= dp[i - 1][j])) {
            diffs.push_back({std::string(1, b[j - 1]), "", j - 1, DiffType::insertion});
            --j;
        } else if (i > 0 && (j == 0 || dp[i - 1][j] <= dp[i][j - 1])) {
            diffs.push_back({std::string(1, a[i - 1]), "", i - 1, DiffType::deletion});
            --i;
        } else {
            diffs.push_back({std::string(1, a[i - 1]), std::string(1, b[j - 1]), i - 1, DiffType::substitution});
            --i;
            --j;
        }
    }

    std::reverse(diffs.begin(), diffs.end());

    std::vector<TextDiff> grouped;
    for (const auto& diff : diffs) {
        if (diff.type == DiffType::insertion || diff.type == DiffType::deletion || diff.type == DiffType::substitution) {
            grouped.push_back(diff);
        }
    }

    return collapseAdjacentDiffs(grouped);
}

std::string EditDetector::extractPattern(const TextDiff& diff)
{
    if (diff.type == DiffType::no_change) {
        return {};
    }

    const std::string before = trim(diff.original);
    const std::string after = trim(diff.replacement);

    if (before.empty() && !after.empty()) {
        return "insert " + after;
    }
    if (!before.empty() && after.empty()) {
        return "delete " + before;
    }

    if (before == after) {
        return "same token";
    }

    return before + " -> " + after;
}

bool EditDetector::shouldLearn(const std::vector<TextDiff>& diffs)
{
    if (diffs.empty()) {
        return false;
    }

    int meaningful = 0;
    for (const auto& diff : diffs) {
        if (diff.type == DiffType::no_change) {
            continue;
        }

        if (isWhitespaceOnly(diff.original) && isWhitespaceOnly(diff.replacement)) {
            continue;
        }

        const std::string original = trim(diff.original);
        const std::string replacement = trim(diff.replacement);
        if (original.empty() && replacement.empty()) {
            continue;
        }

        if (original.size() <= 1 && replacement.size() <= 1) {
            continue;
        }

        if (original == replacement) {
            continue;
        }

        if (isTrivialWordChange(original, replacement)) {
            continue;
        }

        ++meaningful;
    }

    return meaningful > 0;
}

std::vector<std::string> EditDetector::tokenizeWords(const std::string& text)
{
    return splitWords(text);
}

std::string EditDetector::normalizeToken(const std::string& token)
{
    std::string cleaned = trim(token);
    if (cleaned.empty()) {
        return {};
    }

    std::string lowered;
    for (char ch : cleaned) {
        if (std::isalnum(static_cast<unsigned char>(ch))) {
            lowered.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
        }
    }
    return lowered;
}

std::vector<std::string> EditDetector::segmentWords(const std::string& text)
{
    return tokenizeWords(text);
}

std::vector<TextDiff> EditDetector::collapseAdjacentDiffs(const std::vector<TextDiff>& diffs)
{
    if (diffs.empty()) {
        return {};
    }

    std::vector<TextDiff> collapsed;
    for (const auto& diff : diffs) {
        if (collapsed.empty()) {
            collapsed.push_back(diff);
            continue;
        }

        TextDiff& last = collapsed.back();
        const bool sameType = last.type == diff.type;
        const bool nearPosition = diff.position <= last.position + last.original.size() + 1;

        if (sameType && nearPosition) {
            last.original += diff.original;
            last.replacement += diff.replacement;
            last.position = std::min(last.position, diff.position);
        } else {
            collapsed.push_back(diff);
        }
    }

    return collapsed;
}

std::size_t EditDetector::levenshteinDistance(const std::string& a, const std::string& b)
{
    const std::size_t n = a.size();
    const std::size_t m = b.size();
    std::vector<std::vector<std::size_t>> dp(n + 1, std::vector<std::size_t>(m + 1, 0));

    for (std::size_t i = 0; i <= n; ++i) {
        dp[i][0] = i;
    }
    for (std::size_t j = 0; j <= m; ++j) {
        dp[0][j] = j;
    }

    for (std::size_t i = 1; i <= n; ++i) {
        for (std::size_t j = 1; j <= m; ++j) {
            const std::size_t cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            dp[i][j] = std::min({
                dp[i - 1][j] + 1,
                dp[i][j - 1] + 1,
                dp[i - 1][j - 1] + cost
            });
        }
    }

    return dp[n][m];
}

std::pair<std::string, std::string> EditDetector::findWordBoundaryWindow(const std::string& text, std::size_t pos, std::size_t maxSpan)
{
    const std::size_t start = std::max<std::size_t>(0, static_cast<std::size_t>(pos) - maxSpan);
    const std::size_t end = std::min(text.size(), pos + maxSpan);
    return {text.substr(start, pos - start), text.substr(pos, end - pos)};
}

} // namespace flowdictate::adaptive
