#pragma once

namespace flowdictate::adaptive {

class AdaptivePromptBuilder {
public:
    AdaptivePromptBuilder();
    ~AdaptivePromptBuilder();

    const char* build(const char* context) const;
};

} // namespace flowdictate::adaptive
