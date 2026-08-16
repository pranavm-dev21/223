#pragma once

namespace flowdictate::core {

class WhisperEngine {
public:
    WhisperEngine();
    ~WhisperEngine();

    bool initialize();
    void shutdown();
};

} // namespace flowdictate::core
