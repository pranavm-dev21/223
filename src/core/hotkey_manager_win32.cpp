#include "hotkey_manager.h"

#if defined(_WIN32)

#include <atomic>
#include <chrono>
#include <thread>

#include <Windows.h>

namespace flowdictate::core {

class Win32HotkeyManager final : public HotkeyManager {
public:
    Win32HotkeyManager() = default;
    ~Win32HotkeyManager() override
    {
        unregisterHotkey();
    }

    bool registerHotkey() override
    {
        if (registered_.load(std::memory_order_acquire)) {
            return true;
        }

        const int hotkeyId = 1001;
        const UINT modifier = MOD_RALT;
        const UINT vk = VK_OEM_COMMA;

        if (RegisterHotKey(nullptr, hotkeyId, modifier, vk) == FALSE) {
            return false;
        }

        running_.store(true, std::memory_order_release);
        if (!listenerThread_.joinable()) {
            listenerThread_ = std::thread([this]() {
                bool pressed = false;
                while (running_.load(std::memory_order_acquire)) {
                    const bool rightAltDown = (GetAsyncKeyState(VK_RMENU) & 0x8000) != 0;
                    const bool commaDown = (GetAsyncKeyState(VK_OEM_COMMA) & 0x8000) != 0;
                    const bool comboDown = rightAltDown && commaDown;

                    if (comboDown && !pressed) {
                        pressed = true;
                        if (activatedCallback_) {
                            activatedCallback_();
                        }
                    } else if (!comboDown && pressed) {
                        pressed = false;
                        if (releasedCallback_) {
                            releasedCallback_();
                        }
                    }

                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                }
            });
        }

        registered_.store(true, std::memory_order_release);
        return true;
    }

    void unregisterHotkey() override
    {
        if (!registered_.load(std::memory_order_acquire)) {
            return;
        }

        running_.store(false, std::memory_order_release);
        UnregisterHotKey(nullptr, 1001);
        registered_.store(false, std::memory_order_release);

        if (listenerThread_.joinable()) {
            listenerThread_.join();
        }
    }

    bool isRegistered() const noexcept override
    {
        return registered_.load(std::memory_order_acquire);
    }

    void setActivatedCallback(SignalCallback cb) override
    {
        activatedCallback_ = std::move(cb);
    }

    void setReleasedCallback(SignalCallback cb) override
    {
        releasedCallback_ = std::move(cb);
    }

private:
    std::atomic<bool> registered_{false};
    std::atomic<bool> running_{false};
    std::thread listenerThread_;
    SignalCallback activatedCallback_;
    SignalCallback releasedCallback_;
};

std::unique_ptr<HotkeyManager> HotkeyManager::createForCurrentPlatform()
{
    return std::make_unique<Win32HotkeyManager>();
}

} // namespace flowdictate::core

#endif
