#include "audio_engine.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace flowdictate::core {

namespace {

constexpr uint32_t kMiniaudioChannelCount = 1;

uint32_t nextPowerOfTwo(uint32_t value)
{
    if (value == 0) {
        return 1;
    }

    uint32_t power = 1;
    while (power < value) {
        power <<= 1;
    }
    return power;
}

} // namespace

AudioEngine::AudioEngine(uint32_t sampleRate, uint32_t channels, uint32_t captureSeconds, uint32_t ringBufferSeconds)
    : sampleRate_(sampleRate),
      channels_(channels),
      captureFrames_(sampleRate * captureSeconds),
      ringBufferSeconds_(ringBufferSeconds),
      ringCapacityFrames_(nextPowerOfTwo(sampleRate * ringBufferSeconds)),
      maxRecordingFrames_(sampleRate * kMaxRecordingSeconds),
      ringBuffer_(std::make_unique<float[]>(ringCapacityFrames_ * channels_)),
      scratchBuffer_(std::make_unique<float[]>(captureFrames_))
{
    if (sampleRate_ == 0 || channels_ == 0) {
        throw std::invalid_argument("AudioEngine requires a valid sample rate and channel count.");
    }

    if (channels_ != kMiniaudioChannelCount) {
        // The requirement is mono capture, but the class accepts a configurable channels value.
        // For this project we use mono by default and reject unsupported channel layouts.
        throw std::invalid_argument("AudioEngine is configured for mono capture only.");
    }

    std::memset(&deviceConfig_, 0, sizeof(deviceConfig_));
    deviceConfig_ = ma_device_config_init(ma_device_type_capture);
    deviceConfig_.capture.format = ma_format_f32;
    deviceConfig_.capture.channels = channels_;
    deviceConfig_.sampleRate = sampleRate_;
    deviceConfig_.dataCallback = &AudioEngine::miniaudioCallback;
    deviceConfig_.pUserData = this;
}

AudioEngine::~AudioEngine()
{
    stop();
}

bool AudioEngine::start()
{
    if (recording_.load(std::memory_order_acquire)) {
        return true;
    }

    if (ma_device_init(nullptr, &deviceConfig_, &device_) != MA_SUCCESS) {
        return false;
    }

    readIndex_.store(0, std::memory_order_release);
    writeIndex_.store(0, std::memory_order_release);
    rms_.store(0.0f, std::memory_order_release);

    if (ma_device_start(&device_) != MA_SUCCESS) {
        ma_device_uninit(&device_);
        return false;
    }

    recording_.store(true, std::memory_order_release);
    return true;
}

void AudioEngine::stop()
{
    if (!recording_.load(std::memory_order_acquire)) {
        return;
    }

    recording_.store(false, std::memory_order_release);
    ma_device_stop(&device_);
    ma_device_uninit(&device_);
}

bool AudioEngine::isRecording() const noexcept
{
    return recording_.load(std::memory_order_acquire);
}

uint32_t AudioEngine::getBuffer(float* output, uint32_t maxFrames)
{
    if (output == nullptr || maxFrames == 0) {
        return 0;
    }

    const uint32_t available = availableFrames();
    const uint32_t framesToCopy = std::min<uint32_t>(available, maxFrames);
    if (framesToCopy == 0) {
        return 0;
    }

    const uint32_t head = readIndex_.load(std::memory_order_relaxed);
    const uint32_t capacity = ringCapacityFrames_ * channels_;

    for (uint32_t i = 0; i < framesToCopy; ++i) {
        const uint32_t index = (head + i) % ringCapacityFrames_;
        output[i] = ringBuffer_[index * channels_];
    }

    readIndex_.store((head + framesToCopy) % ringCapacityFrames_, std::memory_order_release);

    return framesToCopy;
}

void AudioEngine::setAudioCallback(AudioCallback callback)
{
    onAudioData_ = std::move(callback);
}

float AudioEngine::getRms() const noexcept
{
    return rms_.load(std::memory_order_acquire);
}

uint32_t AudioEngine::availableFrames() const noexcept
{
    const uint32_t write = writeIndex_.load(std::memory_order_acquire);
    const uint32_t read = readIndex_.load(std::memory_order_acquire);

    if (write >= read) {
        return write - read;
    }
    return ringCapacityFrames_ - (read - write);
}

void AudioEngine::processCapturedAudio(const float* input, uint32_t frames)
{
    if (!input || frames == 0) {
        return;
    }

    const uint32_t capacity = ringCapacityFrames_;
    const uint32_t currentWrite = writeIndex_.load(std::memory_order_relaxed);
    const uint32_t nextWrite = (currentWrite + frames) % capacity;

    for (uint32_t i = 0; i < frames; ++i) {
        const uint32_t index = (currentWrite + i) % capacity;
        const size_t base = static_cast<size_t>(index) * channels_;
        ringBuffer_[base] = input[i * channels_];
    }

    const uint32_t totalBuffered = availableFrames();
    if (totalBuffered > maxRecordingFrames_) {
        const uint32_t dropCount = totalBuffered - maxRecordingFrames_;
        readIndex_.store((readIndex_.load(std::memory_order_relaxed) + dropCount) % capacity, std::memory_order_release);
    }

    writeIndex_.store(nextWrite, std::memory_order_release);

    double sumSquares = 0.0;
    for (uint32_t i = 0; i < frames; ++i) {
        const float sample = input[i * channels_];
        sumSquares += static_cast<double>(sample * sample);
    }

    const double meanSquare = sumSquares / static_cast<double>(frames);
    const float currentRms = static_cast<float>(std::sqrt(meanSquare));
    rms_.store(currentRms, std::memory_order_release);

    if (onAudioData_) {
        for (uint32_t i = 0; i < frames; ++i) {
            scratchBuffer_[i] = input[i * channels_];
        }
        onAudioData_(scratchBuffer_.get(), frames);
    }
}

void AudioEngine::miniaudioCallback(ma_device* device, void* output, void* input, ma_uint32 frameCount)
{
    auto* self = static_cast<AudioEngine*>(device->pUserData);
    (void)output;

    if (self == nullptr || input == nullptr || frameCount == 0) {
        return;
    }

    const auto* samples = static_cast<float*>(input);
    self->processCapturedAudio(samples, static_cast<uint32_t>(frameCount));
}

} // namespace flowdictate::core
