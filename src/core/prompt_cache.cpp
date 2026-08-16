#include "prompt_cache.h"

#include <algorithm>

namespace flowdictate::core {

void PromptCache::cachePrompt(const std::string& prompt, const std::vector<int>& tokens)
{
    lastPrompt_ = prompt;
    lastTokens_ = tokens;
}

bool PromptCache::tryReusePrefix(const std::string& newPrompt, std::vector<int>& outTokens, const std::string& modelPath)
{
    if (lastPrompt_.empty() || lastTokens_.empty()) {
        return false;
    }

    const std::size_t overlap = std::min(lastPrompt_.size(), newPrompt.size());
    std::size_t commonLen = 0;
    while (commonLen < overlap && lastPrompt_[commonLen] == newPrompt[commonLen]) {
        ++commonLen;
    }

    if (commonLen < lastPrompt_.size() * 0.8) {
        return false;
    }

    const std::size_t prefixCount = std::min<std::size_t>(lastTokens_.size(), (commonLen * lastTokens_.size()) / std::max<std::size_t>(1, lastPrompt_.size()));
    if (prefixCount > 0) {
        outTokens.insert(outTokens.end(), lastTokens_.begin(), lastTokens_.begin() + static_cast<std::ptrdiff_t>(prefixCount));
    }
    cacheHits_++;
    (void)modelPath;
    return true;
}

void PromptCache::invalidate()
{
    lastPrompt_.clear();
    lastTokens_.clear();
    cacheHits_ = 0;
}

} // namespace flowdictate::core
