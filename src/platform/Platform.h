#pragma once

namespace flowdictate::platform {

class Platform {
public:
    Platform();
    virtual ~Platform();

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
};

} // namespace flowdictate::platform
