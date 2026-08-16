#pragma once

#include <QObject>
#include <QVariant>

#include <atomic>
#include <memory>
#include <string>
#include <vector>

#include "src/adaptive/user_profile_manager.h"
#include "src/core/audio_engine.h"
#include "src/core/hotkey_manager.h"
#include "src/core/llama_engine.h"
#include "src/core/text_typer.h"
#include "src/core/whisper_engine.h"

namespace flowdictate {

class App : public QObject
{
    Q_OBJECT
public:
    static App& instance();

    bool initialize();
    void shutdown();
    int run();

    Q_PROPERTY(bool recording READ isRecording NOTIFY recordingChanged)
    Q_PROPERTY(bool processing READ isProcessing NOTIFY processingChanged)
    Q_PROPERTY(bool success READ hasSuccess NOTIFY successChanged)
    Q_PROPERTY(bool error READ hasError NOTIFY errorChanged)
    Q_PROPERTY(QVariantList waveformData READ waveformData NOTIFY waveformDataChanged)
    Q_PROPERTY(float glowOpacity READ glowOpacity NOTIFY glowOpacityChanged)

    bool isRecording() const noexcept;
    bool isProcessing() const noexcept;
    bool hasSuccess() const noexcept;
    bool hasError() const noexcept;
    QVariantList waveformData() const;
    float glowOpacity() const noexcept;

signals:
    void recordingChanged();
    void processingChanged();
    void successChanged();
    void errorChanged();
    void waveformDataChanged();
    void glowOpacityChanged();

public slots:
    void handleHotkeyPressed();
    void handleHotkeyReleased();
    void handleAudioData(float* buffer, uint32_t frames);
    void setUiState(const QString& state);

private:
    App();
    ~App() override;
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    void setRecordingState(bool enabled);
    void setProcessingState(bool enabled);
    void setSuccessState(bool enabled);
    void setErrorState(bool enabled);
    void updateWaveformFromRms(float rms);
    void scheduleRecovery();

    std::atomic<bool> recording_{false};
    std::atomic<bool> processing_{false};
    std::atomic<bool> success_{false};
    std::atomic<bool> error_{false};
    std::atomic<float> glowOpacity_{0.0f};

    std::vector<float> waveformData_;

    std::unique_ptr<core::AudioEngine> audioEngine_;
    std::unique_ptr<core::WhisperEngine> whisperEngine_;
    std::unique_ptr<core::LlamaEngine> llamaEngine_;
    std::unique_ptr<core::HotkeyManager> hotkeyManager_;
    std::unique_ptr<adaptive::UserProfileManager> profileManager_;
    std::unique_ptr<core::TextTyper> textTyper_;

    std::string activeWindowTitle_;
    std::string lastFinalText_;
    std::string activeDomain_;
    std::string configPath_;
};

} // namespace flowdictate
