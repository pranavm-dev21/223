#pragma once

namespace flowdictate::core {

class WindowMonitor {
public:
    WindowMonitor();
    ~WindowMonitor();

    bool start();
    void stop();
};

} // namespace flowdictate::core
