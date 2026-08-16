#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "prompt_cache.h"

extern "C" {
#include "llama.h"
}

namespace flowdictate::core {

struct LlamaGenerationMetrics {
    std::string text;
    float confidence = 0.0f;
};

class LlamaEngine {
public:
    LlamaEngine();
    explicit LlamaEngine(std::string modelPath);
    ~LlamaEngine();

    bool loadModel(const std::string& modelPath,
                   int ctxSize = 2048,
                   int batchSize = 512,
                   bool useAvx2 = true,
                   bool useCpuOnly = true);
    bool isModelLoaded() const noexcept;

    std::string generate(const std::string& prompt, int maxTokens = 256);
    LlamaGenerationMetrics generateWithMetrics(const std::string& prompt, int maxTokens = 256);
    float getLastConfidence() const noexcept;

    void setContextSize(int ctxSize);
    void setBatchSize(int batchSize);
    void setThreads(int threads);
    
    void invalidatePromptCache() noexcept { promptCache_.invalidate(); }

private:
    bool initializeSampler();
    std::vector<llama_token> tokenize(const std::string& input) const;
    float computeAverageTokenConfidence(const std::vector<float>& tokenLogProbs) const;

    std::string modelPath_;
    std::atomic<bool> modelLoaded_{false};
    std::atomic<float> lastConfidence_{0.0f};
    std::mutex mutex_;

    llama_model* model_ = nullptr;
    llama_context* context_ = nullptr;
    llama_batch batch_{};
    llama_sampler* sampler_ = nullptr;

    int ctxSize_ = 2048;
    int batchSize_ = 512;
    int threads_ = 8;
    
    PromptCache promptCache_;
};

} // namespace flowdictate::core
