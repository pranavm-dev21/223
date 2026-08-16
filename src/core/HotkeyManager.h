#pragma once

namespace flowdictate::core {

class HotkeyManager {
public:
    HotkeyManager();
    ~HotkeyManager();

    bool start();
    void stop();
};

} // namespace flowdictate::core
