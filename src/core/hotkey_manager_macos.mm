#include "hotkey_manager.h"

#if defined(__APPLE__)

#include <Carbon/Carbon.h>
#include <atomic>

namespace flowdictate::core {

class MacOSHotkeyManager final : public HotkeyManager {
public:
    MacOSHotkeyManager() = default;
    ~MacOSHotkeyManager() override
    {
        unregisterHotkey();
    }

    bool registerHotkey() override
    {
        if (registered_.load(std::memory_order_acquire)) {
            return true;
        }

        EventTypeSpec eventTypes[] = {
            { kEventClassKeyboard, kEventHotKeyPressed },
            { kEventClassKeyboard, kEventHotKeyReleased }
        };

        if (InstallEventHandler(GetEventDispatcherTarget(), &handler, 2, eventTypes, this, nullptr) != noErr) {
            return false;
        }

        EventHotKeyID hotKeyID{};
        hotKeyID.signature = 'FHKY';
        hotKeyID.id = 1;

        if (RegisterEventHotKey(kVK_ANSI_Comma,
                                optionKey,
                                hotKeyID,
                                GetEventDispatcherTarget(),
                                0,
                                &hotKeyRef_) != noErr) {
            return false;
        }

        registered_.store(true, std::memory_order_release);
        return true;
    }

    void unregisterHotkey() override
    {
        if (!registered_.load(std::memory_order_acquire)) {
            return;
        }

        if (hotKeyRef_ != nullptr) {
            UnregisterEventHotKey(hotKeyRef_);
            hotKeyRef_ = nullptr;
        }

        registered_.store(false, std::memory_order_release);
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
    static OSStatus handler(EventHandlerCallRef, EventRef event, void* userData)
    {
        auto* self = static_cast<MacOSHotkeyManager*>(userData);
        if (self == nullptr) {
            return eventNotHandledErr;
        }

        const auto kind = GetEventKind(event);
        if (kind == kEventHotKeyPressed && self->activatedCallback_) {
            self->activatedCallback_();
        } else if (kind == kEventHotKeyReleased && self->releasedCallback_) {
            self->releasedCallback_();
        }

        return noErr;
    }

    std::atomic<bool> registered_{false};
    EventHotKeyRef hotKeyRef_ = nullptr;
    SignalCallback activatedCallback_;
    SignalCallback releasedCallback_;
    static constexpr UInt32 optionKey = optionKey;
};

std::unique_ptr<HotkeyManager> HotkeyManager::createForCurrentPlatform()
{
    return std::make_unique<MacOSHotkeyManager>();
}

} // namespace flowdictate::core

#endif
