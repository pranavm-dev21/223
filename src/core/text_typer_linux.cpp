#include "text_typer.h"

#if defined(__linux__)

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XTest.h>

#include <chrono>
#include <cstring>
#include <thread>
#include <mutex>

namespace flowdictate::core {

class LinuxTextTyper final : public TextTyper {
public:
    LinuxTextTyper() : display_(XOpenDisplay(nullptr)) {}
    ~LinuxTextTyper() override
    {
        if (display_ != nullptr) {
            XCloseDisplay(display_);
            display_ = nullptr;
        }
    }

    void typeText(const std::string& text) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (unsigned char ch : text) {
            const KeySym sym = XStringToKeysym(reinterpret_cast<const char*>(&ch));
            KeyCode keyCode = XKeysymToKeycode(display_, sym);
            if (keyCode == 0) {
                continue;
            }

            XTestFakeKeyEvent(display_, keyCode, True, 0);
            XTestFakeKeyEvent(display_, keyCode, False, 0);
            XFlush(display_);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }

    void pasteText(const std::string& text) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        setClipboard(text);

        const auto ctrl = XKeysymToKeycode(display_, XK_Control_L);
        const auto v = XKeysymToKeycode(display_, XK_v);

        XTestFakeKeyEvent(display_, ctrl, True, 0);
        XTestFakeKeyEvent(display_, v, True, 0);
        XTestFakeKeyEvent(display_, v, False, 0);
        XTestFakeKeyEvent(display_, ctrl, False, 0);
        XFlush(display_);
    }

    void setClipboard(const std::string& text) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (display_ == nullptr) {
            return;
        }

        const Atom clipboard = XInternAtom(display_, "CLIPBOARD", False);
        const Atom utf8 = XInternAtom(display_, "UTF8_STRING", False);
        const Window root = DefaultRootWindow(display_);

        XChangeProperty(display_, root, clipboard, utf8, 8, PropModeReplace,
                        reinterpret_cast<const unsigned char*>(text.c_str()),
                        static_cast<int>(text.size()));
        XFlush(display_);
    }

private:
    Display* display_ = nullptr;
    std::mutex mutex_;
};

std::unique_ptr<TextTyper> TextTyper::createForCurrentPlatform()
{
    return std::make_unique<LinuxTextTyper>();
}

} // namespace flowdictate::core

#endif
