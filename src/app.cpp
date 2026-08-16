#include "app.h"

#include <spdlog/spdlog.h>

#include <QCoreApplication>
#include <QFile>
#include <QIODevice>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include <algorithm>
#include <cmath>
#include <exception>
#include <filesystem>

#include "src/utils/input_sanitizer.h"
#include "src/utils/integrity_checker.h"
#include "src/utils/model_verifier.h"

namespace flowdictate {

App::App() = default;

App::~App() = default;

App& App::instance()
{
    static App singleton;
    return singleton;
}

bool App::initialize()
{
    try {
        spdlog::info("FlowDictate initializing runtime");

        configPath_ = "flowdictate.json";
        waveformData_.resize(5, 0.1f);

        if (!flowdictate::utils::IntegrityChecker::verifyDependencies()) {
            spdlog::error("Dependency integrity check failed; critical runtime libraries are missing or corrupted");
            setErrorState(true);
            return false;
        }

        const std::filesystem::path whisperModelPath = "models/ggml-small.bin";
        const std::filesystem::path llamaModelPath = "models/qwen2.5-1.5b-q4_k_m.gguf";
        
        const auto& knownModels = flowdictate::utils::ModelVerifier::knownModels();
        const std::string whisperExpected = knownModels.size() > 0 ? knownModels[0].sha256 : "";
        const std::string llamaExpected = knownModels.size() > 1 ? knownModels[1].sha256 : "";
        
        if (std::filesystem::exists(whisperModelPath)) {
            if (!flowdictate::utils::ModelVerifier::verifyModel(whisperModelPath.string(), whisperExpected)) {
                spdlog::error("Whisper model verification failed for {}. Model may be corrupted or unauthorized.", whisperModelPath.string());
                setErrorState(true);
                return false;
            }
        } else {
            spdlog::error("Whisper model not found at {}", whisperModelPath.string());
            setErrorState(true);
            return false;
        }
        
        if (std::filesystem::exists(llamaModelPath)) {
            if (!flowdictate::utils::ModelVerifier::verifyModel(llamaModelPath.string(), llamaExpected)) {
                spdlog::error("Llama model verification failed for {}. Model may be corrupted or unauthorized.", llamaModelPath.string());
                setErrorState(true);
                return false;
            }
        } else {
            spdlog::error("Llama model not found at {}", llamaModelPath.string());
            setErrorState(true);
            return false;
        }

        audioEngine_ = std::make_unique<core::AudioEngine>();
        whisperEngine_ = std::make_unique<core::WhisperEngine>("models/ggml-small.bin");
        llamaEngine_ = std::make_unique<core::LlamaEngine>("models/qwen2.5-1.5b-q4_k_m.gguf");
        hotkeyManager_ = core::HotkeyManager::createForCurrentPlatform();
        profileManager_ = std::make_unique<adaptive::UserProfileManager>("data/flowdictate.db");
        textTyper_ = core::TextTyper::createForCurrentPlatform();

        if (!audioEngine_ || !whisperEngine_ || !llamaEngine_ || !hotkeyManager_ || !profileManager_ || !textTyper_) {
            setErrorState(true);
            return false;
        }

        audioEngine_->setAudioCallback([this](float* buffer, uint32_t frames) {
            handleAudioData(buffer, frames);
        });

        hotkeyManager_->setActivatedCallback([this]() {
            handleHotkeyPressed();
        });
        hotkeyManager_->setReleasedCallback([this]() {
            handleHotkeyReleased();
        });

        if (!hotkeyManager_->registerHotkey()) {
            spdlog::warn("Hotkey registration failed; continuing in fallback mode");
        }

        QFile configFile(QString::fromStdString(configPath_));
        if (configFile.exists()) {
            if (configFile.open(QIODevice::ReadOnly)) {
                const QByteArray raw = configFile.readAll();
                const QJsonDocument doc = QJsonDocument::fromJson(raw);
                if (doc.isObject()) {
                    const QJsonObject obj = doc.object();
                    if (obj.contains("windowTitle")) {
                        activeWindowTitle_ = obj["windowTitle"].toString().toStdString();
                    }
                }
            }
        }

        setRecordingState(false);
        setProcessingState(false);
        setSuccessState(false);
        setErrorState(false);

        return true;
    }
    catch (const std::exception& ex) {
        spdlog::error("App initialization failed: {}", ex.what());
        setErrorState(true);
        return false;
    }
}

void App::shutdown()
{
    spdlog::info("FlowDictate shutting down");

    if (audioEngine_) {
        audioEngine_->stop();
    }
    if (hotkeyManager_) {
        hotkeyManager_->unregisterHotkey();
    }
    if (profileManager_) {
        profileManager_->updateStyleProfile();
    }
}

int App::run()
{
    if (!initialize()) {
        return 1;
    }
    return QCoreApplication::exec();
}

bool App::isRecording() const noexcept { return recording_.load(std::memory_order_acquire); }
bool App::isProcessing() const noexcept { return processing_.load(std::memory_order_acquire); }
bool App::hasSuccess() const noexcept { return success_.load(std::memory_order_acquire); }
bool App::hasError() const noexcept { return error_.load(std::memory_order_acquire); }
QVariantList App::waveformData() const
{
    QVariantList result;
    for (float value : waveformData_) {
        result.push_back(QVariant(static_cast<double>(value)));
    }
    return result;
}
float App::glowOpacity() const noexcept { return glowOpacity_.load(std::memory_order_acquire); }

void App::handleHotkeyPressed()
{
    try {
        if (audioEngine_ && !audioEngine_->start()) {
            setErrorState(true);
            return;
        }

        if (llamaEngine_) {
            llamaEngine_->invalidatePromptCache();
        }

        setRecordingState(true);
        setProcessingState(false);
        setSuccessState(false);
        setErrorState(false);
        glowOpacity_.store(0.6f, std::memory_order_release);
        emit glowOpacityChanged();
    }
    catch (const std::exception& ex) {
        spdlog::error("Hotkey press failed: {}", ex.what());
        setErrorState(true);
    }
}

void App::handleHotkeyReleased()
{
    try {
        if (audioEngine_) {
            audioEngine_->stop();
        }

        setRecordingState(false);
        setProcessingState(true);
        setSuccessState(false);
        setErrorState(false);

        std::vector<float> captured;
        if (audioEngine_) {
            const uint32_t frames = audioEngine_->availableFrames();
            captured.resize(frames);
            audioEngine_->getBuffer(captured.data(), frames);
        }

        if (!whisperEngine_ || !whisperEngine_->isModelLoaded()) {
            setErrorState(true);
            return;
        }

        const std::string rawText = whisperEngine_->transcribe(captured);
        if (rawText.empty()) {
            setErrorState(true);
            return;
        }

        const std::string sanitizedTranscript = flowdictate::utils::InputSanitizer::sanitizeForPrompt(rawText);
        activeDomain_ = "general";
        std::string filteredText = sanitizedTranscript;
        if (llamaEngine_ && llamaEngine_->isModelLoaded()) {
            filteredText = llamaEngine_->generate(sanitizedTranscript, 128);
        }
        filteredText = flowdictate::utils::InputSanitizer::sanitizeOutput(filteredText);

        lastFinalText_ = filteredText;
        if (textTyper_) {
            textTyper_->typeText(lastFinalText_);
        }

        setSuccessState(true);
        setProcessingState(false);
        scheduleRecovery();
    }
    catch (const std::exception& ex) {
        spdlog::error("Hotkey release handling failed: {}", ex.what());
        setErrorState(true);
    }
}

void App::handleAudioData(float* buffer, uint32_t frames)
{
    if (!buffer || frames == 0) {
        return;
    }

    float rms = 0.0f;
    for (uint32_t i = 0; i < frames; ++i) {
        const float sample = buffer[i];
        rms += sample * sample;
    }
    if (frames > 0) {
        rms = std::sqrt(rms / static_cast<float>(frames));
    }

    updateWaveformFromRms(rms);
}

void App::setUiState(const QString& state)
{
    if (state == "recording") {
        setRecordingState(true);
        setProcessingState(false);
        setSuccessState(false);
        setErrorState(false);
    }
    else if (state == "processing") {
        setRecordingState(false);
        setProcessingState(true);
        setSuccessState(false);
        setErrorState(false);
    }
    else if (state == "success") {
        setRecordingState(false);
        setProcessingState(false);
        setSuccessState(true);
        setErrorState(false);
    }
    else if (state == "error") {
        setRecordingState(false);
        setProcessingState(false);
        setSuccessState(false);
        setErrorState(true);
    }
    else {
        setRecordingState(false);
        setProcessingState(false);
        setSuccessState(false);
        setErrorState(false);
    }
}

void App::setRecordingState(bool enabled)
{
    if (recording_.load(std::memory_order_acquire) == enabled) {
        return;
    }
    recording_.store(enabled, std::memory_order_release);
    emit recordingChanged();
}

void App::setProcessingState(bool enabled)
{
    if (processing_.load(std::memory_order_acquire) == enabled) {
        return;
    }
    processing_.store(enabled, std::memory_order_release);
    emit processingChanged();
}

void App::setSuccessState(bool enabled)
{
    if (success_.load(std::memory_order_acquire) == enabled) {
        return;
    }
    success_.store(enabled, std::memory_order_release);
    emit successChanged();
}

void App::setErrorState(bool enabled)
{
    if (error_.load(std::memory_order_acquire) == enabled) {
        return;
    }
    error_.store(enabled, std::memory_order_release);
    if (enabled) {
        spdlog::error("FlowDictate entered error state");
    }
    emit errorChanged();
}

void App::updateWaveformFromRms(float rms)
{
    waveformData_.resize(5, 0.1f);
    for (size_t i = 0; i < waveformData_.size(); ++i) {
        const float base = 0.15f + 0.85f * static_cast<float>(i + 1) / static_cast<float>(waveformData_.size() + 1);
        waveformData_[i] = std::clamp(rms * base * 2.5f, 0.0f, 1.0f);
    }
    emit waveformChanged();

    glowOpacity_.store(std::clamp(rms * 1.4f, 0.0f, 0.75f), std::memory_order_release);
    emit glowOpacityChanged();
}

void App::scheduleRecovery()
{
    QTimer::singleShot(2500, this, [this]() {
        setSuccessState(false);
        setProcessingState(false);
        setRecordingState(false);
        setErrorState(false);
        glowOpacity_.store(0.0f, std::memory_order_release);
        emit glowOpacityChanged();
    });
}

} // namespace flowdictate
