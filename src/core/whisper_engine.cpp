#include "whisper_engine.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace flowdictate::core {

namespace {

constexpr int kMaxSegments = 1;

float computeSegmentConfidence(const whisper_context* context, const whisper_state* state, int segmentIndex)
{
    if (context == nullptr || state == nullptr) {
        return 0.0f;
    }

    const int nTokens = whisper_full_n_tokens(context, state);
    if (nTokens <= 0) {
        return 0.0f;
    }

    float confidenceSum = 0.0f;
    int validTokens = 0;

    for (int i = 0; i < nTokens; ++i) {
        const auto token = whisper_full_get_token_data(context, state, i);
        if (token == nullptr) {
            continue;
        }

        const auto prob = token->logit;
        if (std::isfinite(prob)) {
            confidenceSum += prob;
            ++validTokens;
        }
    }

    if (validTokens == 0) {
        return 0.0f;
    }

    return std::clamp(confidenceSum / static_cast<float>(validTokens), 0.0f, 1.0f);
}

} // namespace

WhisperEngine::WhisperEngine() = default;

WhisperEngine::WhisperEngine(std::string modelPath)
    : modelPath_(std::move(modelPath))
{
    if (!modelPath_.empty()) {
        loadModel(modelPath_);
    }
}

WhisperEngine::~WhisperEngine()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (context_ != nullptr) {
        whisper_free(context_);
        context_ = nullptr;
    }
    modelLoaded_.store(false, std::memory_order_release);
}

bool WhisperEngine::loadModel(const std::string& modelPath)
{
    std::lock_guard<std::mutex> lock(mutex_);

    if (modelPath.empty()) {
        return false;
    }

    if (context_ != nullptr) {
        whisper_free(context_);
        context_ = nullptr;
    }

    context_ = whisper_init_from_file(modelPath.c_str());
    if (context_ == nullptr) {
        modelLoaded_.store(false, std::memory_order_release);
        return false;
    }

    modelPath_ = modelPath;
    modelLoaded_.store(true, std::memory_order_release);
    confidence_.store(0.0f, std::memory_order_release);

    initializeParams();
    return true;
}

bool WhisperEngine::isModelLoaded() const noexcept
{
    return modelLoaded_.load(std::memory_order_acquire);
}

std::string WhisperEngine::transcribe(const std::vector<float>& pcm)
{
    if (pcm.empty()) {
        return {};
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (context_ == nullptr) {
        return {};
    }

    std::string result;
    whisper_full_params params = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
    params.language = language_.c_str();
    params.translate = translate_ ? 1 : 0;
    params.no_context = noContext_ ? 1 : 0;
    params.single_segment = true;
    params.print_progress = false;
    params.print_special = false;
    params.print_realtime = false;
    params.speed_up = true;
    params.n_threads = std::max(1, std::min(8, static_cast<int>(std::thread::hardware_concurrency())));

    if (whisper_full(context_, params, pcm.data(), static_cast<int>(pcm.size())) != 0) {
        return {};
    }

    const int nSegments = whisper_full_n_segments(context_);
    if (nSegments <= 0) {
        return {};
    }

    std::string buffer;
    for (int i = 0; i < nSegments; ++i) {
        const char* text = whisper_full_get_segment_text(context_, i);
        if (text != nullptr) {
            buffer += text;
        }
    }

    result = buffer;

    auto* state = whisper_get_state(context_);
    if (state != nullptr) {
        confidence_.store(computeSegmentConfidence(context_, state, 0), std::memory_order_release);
    }

    return result;
}

float WhisperEngine::getConfidence() const noexcept
{
    return confidence_.load(std::memory_order_acquire);
}

void WhisperEngine::setLanguage(const std::string& language)
{
    language_ = language.empty() ? "en" : language;
}

void WhisperEngine::setTranslate(bool translate)
{
    translate_ = translate;
}

void WhisperEngine::setNoContext(bool noContext)
{
    noContext_ = noContext;
}

bool WhisperEngine::initializeParams()
{
    if (context_ == nullptr) {
        return false;
    }

    ctxParams_ = whisper_context_default_params();
    return true;
}

} // namespace flowdictate::core
