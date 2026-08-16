#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

extern "C" {
#include "whisper.h"
}

namespace flowdictate::core {

class WhisperEngine {
public:
    WhisperEngine();
    explicit WhisperEngine(std::string modelPath);
    ~WhisperEngine();

    bool loadModel(const std::string& modelPath);
    bool isModelLoaded() const noexcept;

    std::string transcribe(const std::vector<float>& pcm);
    float getConfidence() const noexcept;

    void setLanguage(const std::string& language);
    void setTranslate(bool translate);
    void setNoContext(bool noContext);

private:
    bool initializeParams();
    std::string modelPath_;
    std::string language_ = "en";
    bool translate_ = false;
    bool noContext_ = true;

    std::atomic<bool> modelLoaded_{false};
    std::atomic<float> confidence_{0.0f};
    mutable std::mutex mutex_;
    struct whisper_context* context_ = nullptr;
    struct whisper_ctx_params ctxParams_{};
};

} // namespace flowdictate::core
