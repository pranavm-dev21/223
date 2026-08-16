#pragma once

#include <string>
#include <vector>

namespace flowdictate::utils {

class InputSanitizer {
public:
    static std::string sanitizeForPrompt(const std::string& rawTranscript);
    static std::string sanitizeOutput(const std::string& llmOutput);

private:
    static const std::vector<std::string>& injectionPatterns();
};

} // namespace flowdictate::utils
