#include "text_typer.h"

#if defined(_WIN32)

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

#include <windows.h>

namespace flowdictate::core {

class Win32TextTyper final : public TextTyper {
public:
    Win32TextTyper() = default;
    ~Win32TextTyper() override = default;

    void typeText(const std::string& text) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (unsigned char ch : text) {
            INPUT input{};
            input.type = INPUT_KEYBOARD;
            input.ki.wScan = static_cast<WORD>(ch);
            input.ki.dwFlags = KEYEVENTF_UNICODE;
            SendInput(1, &input, sizeof(INPUT));
            input.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
            SendInput(1, &input, sizeof(INPUT));
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }

    void pasteText(const std::string& text) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        setClipboard(text);

        INPUT inputs[4]{};
        inputs[0].type = INPUT_KEYBOARD;
        inputs[0].ki.wVk = VK_CONTROL;

        inputs[1].type = INPUT_KEYBOARD;
        inputs[1].ki.wVk = 'V';

        inputs[2].type = INPUT_KEYBOARD;
        inputs[2].ki.wVk = 'V';
        inputs[2].ki.dwFlags = KEYEVENTF_KEYUP;

        inputs[3].type = INPUT_KEYBOARD;
        inputs[3].ki.wVk = VK_CONTROL;
        inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;

        SendInput(4, inputs, sizeof(INPUT));
    }

    void setClipboard(const std::string& text) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!OpenClipboard(nullptr)) {
            return;
        }
        EmptyClipboard();

        const size_t size = text.size() + 1;
        HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, size);
        if (mem == nullptr) {
            CloseClipboard();
            return;
        }

        char* data = static_cast<char*>(GlobalLock(mem));
        if (data != nullptr) {
            std::memcpy(data, text.c_str(), text.size() + 1);
            GlobalUnlock(mem);
            SetClipboardData(CF_TEXT, mem);
        }

        CloseClipboard();
    }

private:
    std::mutex mutex_;
};

std::unique_ptr<TextTyper> TextTyper::createForCurrentPlatform()
{
    return std::make_unique<Win32TextTyper>();
}

} // namespace flowdictate::core

#endif
