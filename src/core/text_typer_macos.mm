#include "text_typer.h"

#if defined(__APPLE__)

#include <ApplicationServices/ApplicationServices.h>
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <Foundation/Foundation.h>

#include <atomic>
#include <chrono>
#include <cstring>
#include <thread>

namespace flowdictate::core {

class MacOSTextTyper final : public TextTyper {
public:
    MacOSTextTyper() = default;
    ~MacOSTextTyper() override = default;

    void typeText(const std::string& text) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (unsigned char ch : text) {
            CGEventRef keyDown = CGEventCreateKeyboardEvent(nullptr, (CGKeyCode)ch, true);
            CGEventRef keyUp = CGEventCreateKeyboardEvent(nullptr, (CGKeyCode)ch, false);
            CGEventPost(kCGAnnotatedSessionEventTap, keyDown);
            CGEventPost(kCGAnnotatedSessionEventTap, keyUp);
            CFRelease(keyDown);
            CFRelease(keyUp);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }

    void pasteText(const std::string& text) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        setClipboard(text);

        CGEventRef cmdDown = CGEventCreateKeyboardEvent(nullptr, kVK_Command, true);
        CGEventRef vDown = CGEventCreateKeyboardEvent(nullptr, kVK_ANSI_V, true);
        CGEventRef vUp = CGEventCreateKeyboardEvent(nullptr, kVK_ANSI_V, false);
        CGEventRef cmdUp = CGEventCreateKeyboardEvent(nullptr, kVK_Command, false);

        CGEventPost(kCGAnnotatedSessionEventTap, cmdDown);
        CGEventPost(kCGAnnotatedSessionEventTap, vDown);
        CGEventPost(kCGAnnotatedSessionEventTap, vUp);
        CGEventPost(kCGAnnotatedSessionEventTap, cmdUp);

        CFRelease(cmdDown);
        CFRelease(vDown);
        CFRelease(vUp);
        CFRelease(cmdUp);
    }

    void setClipboard(const std::string& text) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        @autoreleasepool {
            NSString* nsText = [NSString stringWithUTF8String:text.c_str()];
            NSPasteboard* pasteboard = [NSPasteboard generalPasteboard];
            [pasteboard clearContents];
            [pasteboard setString:nsText forType:NSPasteboardTypeString];
        }
    }

private:
    std::mutex mutex_;
};

std::unique_ptr<TextTyper> TextTyper::createForCurrentPlatform()
{
    return std::make_unique<MacOSTextTyper>();
}

} // namespace flowdictate::core

#endif
