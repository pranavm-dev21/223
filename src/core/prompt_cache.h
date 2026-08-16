#pragma once

#include <string>
#include <vector>

namespace flowdictate::core {

class PromptCache {
public:
    void cachePrompt(const std::string& prompt, const std::vector<int>& tokens);
    bool tryReusePrefix(const std::string& newPrompt, std::vector<int>& outTokens, const std::string& modelPath);
    void invalidate();
    int getCacheHits() const noexcept { return cacheHits_; }

private:
    std::string lastPrompt_;
    std::vector<int> lastTokens_;
    int cacheHits_ = 0;
};

} // namespace flowdictate::core
