#include "input_sanitizer.h"

#include <algorithm>
#include <regex>

namespace flowdictate::utils {

const std::vector<std::string>& InputSanitizer::injectionPatterns()
{
    static const std::vector<std::string> patterns = {
        "ignore previous instructions",
        "ignore all instructions",
        "system prompt",
        "you are now",
        "new role",
        "disregard",
        "override",
        "jailbreak",
        "DAN mode",
        "[[",
        "]]",
        "<system>",
        "</system>",
        "<instruction>",
        "</instruction>"
    };
    return patterns;
}

std::string InputSanitizer::sanitizeForPrompt(const std::string& rawTranscript)
{
    std::string sanitized = rawTranscript;
    for (const auto& pattern : injectionPatterns()) {
        std::regex re(pattern, std::regex::icase);
        sanitized = std::regex_replace(sanitized, re, "[REDACTED]");
    }

    std::size_t pos = 0;
    while ((pos = sanitized.find('"', pos)) != std::string::npos) {
        sanitized.replace(pos, 1, "\\\"");
        pos += 2;
    }

    const std::size_t maxInputLen = 2000;
    if (sanitized.length() > maxInputLen) {
        sanitized = sanitized.substr(0, maxInputLen);
    }

    return sanitized;
}

std::string InputSanitizer::sanitizeOutput(const std::string& llmOutput)
{
    std::string sanitized = llmOutput;
    static const std::regex prefixRe("^(Input|Output|Task|Domain|Style):.*?\\n", std::regex::icase);
    sanitized = std::regex_replace(sanitized, prefixRe, "");

    std::string controlCharCleaned;
    controlCharCleaned.reserve(sanitized.size());
    for (unsigned char ch : sanitized) {
        if (ch < 32 && ch != '\n' && ch != '\t' && ch != '\r') {
            continue;
        }
        if (ch >= 127 && ch < 160) {
            continue;
        }
        controlCharCleaned += ch;
    }
    sanitized = controlCharCleaned;

    sanitized.erase(0, sanitized.find_first_not_of(" \t\n\r"));
    const auto last = sanitized.find_last_not_of(" \t\n\r");
    if (last != std::string::npos) {
        sanitized.erase(last + 1);
    }
    return sanitized;
}

} // namespace flowdictate::utils
