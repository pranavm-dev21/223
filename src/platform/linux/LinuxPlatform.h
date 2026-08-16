#pragma once

#include "src/platform/Platform.h"

namespace flowdictate::platform::linux {

class LinuxPlatform final : public Platform {
public:
    LinuxPlatform();
    ~LinuxPlatform() override;

    bool initialize() override;
    void shutdown() override;
};

} // namespace flowdictate::platform::linux
