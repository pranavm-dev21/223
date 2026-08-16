#pragma once

#include <string>
#include <memory>

namespace flowdictate::core {

class TextTyper {
public:
    virtual ~TextTyper() = default;

    virtual void typeText(const std::string& text) = 0;
    virtual void pasteText(const std::string& text) = 0;
    virtual void setClipboard(const std::string& text) = 0;

    static std::unique_ptr<TextTyper> createForCurrentPlatform();
};

} // namespace flowdictate::core
