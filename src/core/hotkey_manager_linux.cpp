#include "hotkey_manager.h"

#if defined(__linux__)

#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include <atomic>
#include <chrono>
#include <thread>

namespace flowdictate::core {

class LinuxHotkeyManager final : public HotkeyManager {
public:
    LinuxHotkeyManager() : display_(XOpenDisplay(nullptr)) {}
    ~LinuxHotkeyManager() override
    {
        unregisterHotkey();
        if (display_ != nullptr) {
            XCloseDisplay(display_);
            display_ = nullptr;
        }
    }

    bool registerHotkey() override
    {
        if (display_ == nullptr) {
            return false;
        }

        if (registered_.load(std::memory_order_acquire)) {
            return true;
        }

        Window root = DefaultRootWindow(display_);
        KeySym keySym = XK_comma;
        KeyCode keyCode = XKeysymToKeycode(display_, keySym);
        if (keyCode == 0) {
            return false;
        }

        XGrabKey(display_, keyCode, Mod1Mask, root, True, GrabModeAsync, GrabModeAsync);
        XSelectInput(display_, root, KeyPressMask | KeyReleaseMask);

        running_.store(true, std::memory_order_release);
        if (!eventThread_.joinable()) {
            eventThread_ = std::thread([this]() {
                while (running_.load(std::memory_order_acquire)) {
                    XEvent event{};
                    if (XPending(display_) <= 0) {
                        std::this_thread::sleep_for(std::chrono::milliseconds(10));
                        continue;
                    }

                    XNextEvent(display_, &event);
                    if (event.type == KeyPress) {
                        const auto state = event.xkey.state;
                        if ((state & Mod1Mask) != 0 && XLookupKeysym(&event.xkey, 0) == XK_comma) {
                            if (activatedCallback_) {
                                activatedCallback_();
                            }
                        }
                    } else if (event.type == KeyRelease) {
                        const auto state = event.xkey.state;
                        if ((state & Mod1Mask) != 0 && XLookupKeysym(&event.xkey, 0) == XK_comma) {
                            if (releasedCallback_) {
                                releasedCallback_();
                            }
                        }
                    }
                }
            });
        }

        registered_.store(true, std::memory_order_release);
        return true;
    }

    void unregisterHotkey() override
    {
        if (display_ == nullptr || !registered_.load(std::memory_order_acquire)) {
            return;
        }

        running_.store(false, std::memory_order_release);
        XUngrabKey(display_, AnyKey, Mod1Mask, DefaultRootWindow(display_));
        registered_.store(false, std::memory_order_release);

        if (eventThread_.joinable()) {
            eventThread_.join();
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
    Display* display_ = nullptr;
    std::atomic<bool> registered_{false};
    std::atomic<bool> running_{false};
    std::thread eventThread_;
    SignalCallback activatedCallback_;
    SignalCallback releasedCallback_;
};

std::unique_ptr<HotkeyManager> HotkeyManager::createForCurrentPlatform()
{
    return std::make_unique<LinuxHotkeyManager>();
}

} // namespace flowdictate::core

#endif
