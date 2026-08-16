#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <string>

namespace flowdictate::core {

class HotkeyManager {
public:
    using SignalCallback = std::function<void()>;

    virtual ~HotkeyManager() = default;

    virtual bool registerHotkey() = 0;
    virtual void unregisterHotkey() = 0;
    virtual bool isRegistered() const noexcept = 0;

    virtual void setActivatedCallback(SignalCallback cb) = 0;
    virtual void setReleasedCallback(SignalCallback cb) = 0;

    static std::unique_ptr<HotkeyManager> createForCurrentPlatform();
};

} // namespace flowdictate::core
