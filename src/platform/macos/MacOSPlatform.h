#pragma once

#include "src/platform/Platform.h"

namespace flowdictate::platform::macos {

class MacOSPlatform final : public Platform {
public:
    MacOSPlatform();
    ~MacOSPlatform() override;

    bool initialize() override;
    void shutdown() override;
};

} // namespace flowdictate::platform::macos
