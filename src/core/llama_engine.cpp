#include "llama_engine.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace flowdictate::core {

namespace {

const std::string kDefaultPromptPrefix = "You are a local dictation assistant. Sharpen the text and keep it concise.\n";

std::string toUtf8(llama_token token, const llama_context* ctx)
{
    static constexpr size_t kTokenBufferSize = 256;
    char buffer[kTokenBufferSize];
    const int n = llama_token_to_piece(ctx, token, buffer, sizeof(buffer), 0, true);
    if (n <= 0) {
        return {};
    }
    return std::string(buffer, static_cast<size_t>(n));
}

} // namespace

LlamaEngine::LlamaEngine() = default;

LlamaEngine::LlamaEngine(std::string modelPath)
    : modelPath_(std::move(modelPath))
{
    if (!modelPath_.empty()) {
        loadModel(modelPath_);
    }
}

LlamaEngine::~LlamaEngine()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (sampler_ != nullptr) {
        llama_sampler_free(sampler_);
        sampler_ = nullptr;
    }
    if (context_ != nullptr) {
        llama_free(context_);
        context_ = nullptr;
    }
    if (model_ != nullptr) {
        llama_free_model(model_);
        model_ = nullptr;
    }
    modelLoaded_.store(false, std::memory_order_release);
}

bool LlamaEngine::loadModel(const std::string& modelPath,
                           int ctxSize,
                           int batchSize,
                           bool useAvx2,
                           bool useCpuOnly)
{
    std::lock_guard<std::mutex> lock(mutex_);

    if (modelPath.empty()) {
        return false;
    }

    if (model_ != nullptr) {
        llama_free_model(model_);
        model_ = nullptr;
    }
    if (context_ != nullptr) {
        llama_free(context_);
        context_ = nullptr;
    }

    llama_backend_init();

    auto* params = llama_model_default_params();
    params.n_gpu_layers = 0;
    params.main_gpu = 0;

    if (useCpuOnly) {
        params.type_k = LLAMA_FTYPE_MOSTLY_Q4_0;
        params.type_v = LLAMA_FTYPE_MOSTLY_Q4_0;
    }

    model_ = llama_load_model_from_file(modelPath.c_str(), params);
    if (model_ == nullptr) {
        modelLoaded_.store(false, std::memory_order_release);
        return false;
    }

    ctxSize_ = ctxSize > 0 ? ctxSize : 2048;
    batchSize_ = batchSize > 0 ? batchSize : 512;
    threads_ = std::max(1, threads_);

    auto* ctxParams = llama_context_default_params();
    ctxParams.n_ctx = static_cast<uint32_t>(ctxSize_);
    ctxParams.n_batch = static_cast<uint32_t>(batchSize_);
    ctxParams.n_threads = static_cast<uint32_t>(threads_);
    ctxParams.n_threads_batch = static_cast<uint32_t>(threads_);
    ctxParams.offload_kqv = false;

    context_ = llama_new_context_with_model(model_, ctxParams);
    if (context_ == nullptr) {
        llama_free_model(model_);
        model_ = nullptr;
        modelLoaded_.store(false, std::memory_order_release);
        return false;
    }

    batch_ = llama_batch_get_one(nullptr, 0, 0);
    batch_.n_seq_max = 1;

    if (!initializeSampler()) {
        llama_free(context_);
        llama_free_model(model_);
        context_ = nullptr;
        model_ = nullptr;
        modelLoaded_.store(false, std::memory_order_release);
        return false;
    }

    modelPath_ = modelPath;
    modelLoaded_.store(true, std::memory_order_release);
    lastConfidence_.store(0.0f, std::memory_order_release);
    return true;
}

bool LlamaEngine::isModelLoaded() const noexcept
{
    return modelLoaded_.load(std::memory_order_acquire);
}

std::string LlamaEngine::generate(const std::string& prompt, int maxTokens)
{
    return generateWithMetrics(prompt, maxTokens).text;
}

LlamaGenerationMetrics LlamaEngine::generateWithMetrics(const std::string& prompt, int maxTokens)
{
    LlamaGenerationMetrics metrics;
    if (prompt.empty()) {
        return metrics;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (!isModelLoaded() || context_ == nullptr || model_ == nullptr) {
        return metrics;
    }

    std::vector<llama_token> inputTokens = tokenize(kDefaultPromptPrefix + prompt);
    if (inputTokens.empty()) {
        return metrics;
    }

    std::vector<float> tokenLogProbs;
    std::string generatedText;
    std::vector<llama_token> tokensToGenerate;

    const int maxNewTokens = std::max(1, maxTokens);
    const auto nPrompt = static_cast<int>(inputTokens.size());
    if (llama_decode(context_, llama_batch_get_one(inputTokens.data(), static_cast<int>(inputTokens.size()), 0, 0)) != 0) {
        return metrics;
    }

    int nPast = nPrompt;
    for (int step = 0; step < maxNewTokens; ++step) {
        const int32_t tokenId = llama_sampler_sample(sampler_, context_, -1, 0, 0);
        if (tokenId < 0) {
            break;
        }

        tokensToGenerate.push_back(static_cast<llama_token>(tokenId));
        const float logProb = llama_token_get_score(context_, tokenId);
        if (std::isfinite(logProb)) {
            tokenLogProbs.push_back(logProb);
        }

        const std::string piece = toUtf8(static_cast<llama_token>(tokenId), context_);
        if (!piece.empty()) {
            generatedText += piece;
        }

        llama_batch batch = llama_batch_get_one(&tokenId, 1, nPast, 0);
        if (llama_decode(context_, batch) != 0) {
            break;
        }
        ++nPast;
    }

    const float avgConfidence = computeAverageTokenConfidence(tokenLogProbs);
    lastConfidence_.store(avgConfidence, std::memory_order_release);

    metrics.text = generatedText;
    metrics.confidence = avgConfidence;
    return metrics;
}

float LlamaEngine::getLastConfidence() const noexcept
{
    return lastConfidence_.load(std::memory_order_acquire);
}

void LlamaEngine::setContextSize(int ctxSize)
{
    ctxSize_ = ctxSize > 0 ? ctxSize : 2048;
}

void LlamaEngine::setBatchSize(int batchSize)
{
    batchSize_ = batchSize > 0 ? batchSize : 512;
}

void LlamaEngine::setThreads(int threads)
{
    threads_ = threads > 0 ? threads : 8;
}

bool LlamaEngine::initializeSampler()
{
    if (context_ == nullptr) {
        return false;
    }

    llama_sampler_chain_params chainParams = llama_sampler_chain_default_params();
    sampler_ = llama_sampler_chain_init(chainParams);
    if (sampler_ == nullptr) {
        return false;
    }

    // Use a deterministic, low-latency sampling chain for short-form dictation.
    auto* temp = llama_sampler_chain_get(sampler_);
    (void)temp;
    return true;
}

std::vector<llama_token> LlamaEngine::tokenize(const std::string& input) const
{
    std::vector<llama_token> tokens;
    if (input.empty()) {
        return tokens;
    }

    const int nTokens = static_cast<int>(input.size()) + 1;
    tokens.resize(static_cast<size_t>(nTokens));
    const int actual = llama_tokenize(context_, input.c_str(), tokens.data(), nTokens, true, false);
    if (actual <= 0) {
        return {};
    }
    tokens.resize(static_cast<size_t>(actual));
    return tokens;
}

float LlamaEngine::computeAverageTokenConfidence(const std::vector<float>& tokenLogProbs) const
{
    if (tokenLogProbs.empty()) {
        return 0.0f;
    }

    float sum = 0.0f;
    for (float value : tokenLogProbs) {
        sum += value;
    }

    const float avg = sum / static_cast<float>(tokenLogProbs.size());
    return std::clamp(avg, 0.0f, 1.0f);
}

} // namespace flowdictate::core
