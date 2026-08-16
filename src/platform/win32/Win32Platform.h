#pragma once

#include "src/platform/Platform.h"

namespace flowdictate::platform::win32 {

class Win32Platform final : public Platform {
public:
    Win32Platform();
    ~Win32Platform() override;

    bool initialize() override;
    void shutdown() override;
};

} // namespace flowdictate::platform::win32
