#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

#include <miniaudio.h>

namespace flowdictate::core {

class AudioEngine {
public:
    static constexpr uint32_t kDefaultSampleRate = 16000;
    static constexpr uint32_t kDefaultChannels = 1;
    static constexpr uint32_t kDefaultCaptureSeconds = 5;
    static constexpr uint32_t kDefaultRingBufferSeconds = 10;
    static constexpr uint32_t kMaxRecordingSeconds = 120;

    using AudioCallback = std::function<void(float* buffer, uint32_t frames)>;

    explicit AudioEngine(
        uint32_t sampleRate = kDefaultSampleRate,
        uint32_t channels = kDefaultChannels,
        uint32_t captureSeconds = kDefaultCaptureSeconds,
        uint32_t ringBufferSeconds = kDefaultRingBufferSeconds);
    ~AudioEngine();

    bool start();
    void stop();
    bool isRecording() const noexcept;

    uint32_t getBuffer(float* output, uint32_t maxFrames);
    void setAudioCallback(AudioCallback callback);
    float getRms() const noexcept;
    uint32_t availableFrames() const noexcept;

private:
    void processCapturedAudio(const float* input, uint32_t frames);
    static void miniaudioCallback(ma_device* device, void* output, void* input, ma_uint32 frameCount);

    uint32_t sampleRate_;
    uint32_t channels_;
    uint32_t captureFrames_;
    uint32_t ringCapacityFrames_;
    uint32_t ringBufferSeconds_;
    uint32_t maxRecordingFrames_;

    ma_device device_{};
    ma_device_config deviceConfig_{};

    std::atomic<bool> recording_{false};
    std::atomic<uint32_t> readIndex_{0};
    std::atomic<uint32_t> writeIndex_{0};
    std::atomic<float> rms_{0.0f};

    std::unique_ptr<float[]> ringBuffer_;
    std::unique_ptr<float[]> scratchBuffer_;
    AudioCallback onAudioData_;
};

} // namespace flowdictate::core
