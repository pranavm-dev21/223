#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace flowdictate::adaptive {

struct Correction {
    int64_t id = -1;
    std::string rawTranscript;
    std::string modelOutput;
    std::string userCorrection;
    std::string contextWindow;
    std::string domain = "general";
    float confidence = 0.0f;
    std::time_t timestamp = 0;
};

struct UserProfile {
    std::string formalityLevel = "balanced";
    bool prefersContractions = true;
    bool prefersOxfordComma = true;
    bool capitalizeAcronyms = true;
    std::vector<std::string> commonJargon;
    std::vector<std::string> bannedPhrases;
    std::string activeDomain = "general";
};

} // namespace flowdictate::adaptive
