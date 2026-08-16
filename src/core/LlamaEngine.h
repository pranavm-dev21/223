#pragma once

namespace flowdictate::core {

class LlamaEngine {
public:
    LlamaEngine();
    ~LlamaEngine();

    bool initialize();
    void shutdown();
};

} // namespace flowdictate::core
