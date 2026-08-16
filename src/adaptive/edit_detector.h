#pragma once

#include <string>
#include <vector>

namespace flowdictate::adaptive {

enum class DiffType {
    insertion,
    deletion,
    substitution,
    no_change
};

struct TextDiff {
    std::string original;
    std::string replacement;
    std::size_t position = 0;
    DiffType type = DiffType::no_change;
};

class EditDetector {
public:
    static std::vector<TextDiff> computeDiff(const std::string& original, const std::string& modified);
    static std::string extractPattern(const TextDiff& diff);
    static bool shouldLearn(const std::vector<TextDiff>& diffs);

private:
    static std::vector<std::string> tokenizeWords(const std::string& text);
    static std::string normalizeToken(const std::string& token);
    static std::vector<std::string> segmentWords(const std::string& text);
    static std::vector<TextDiff> collapseAdjacentDiffs(const std::vector<TextDiff>& diffs);
    static std::size_t levenshteinDistance(const std::string& a, const std::string& b);
    static std::pair<std::string, std::string> findWordBoundaryWindow(const std::string& text, std::size_t pos, std::size_t maxSpan);
};

} // namespace flowdictate::adaptive
