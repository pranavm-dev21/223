#pragma once

#include <string>
#include <vector>

namespace flowdictate::adaptive {

struct UserProfile {
    std::string name;
    std::string locale = "en-US";
    std::string formality = "balanced";
    bool useContractions = true;
    bool useOxfordComma = true;
    bool capitalizeProperNouns = true;
    std::vector<std::string> jargon;
    std::vector<std::string> preferredPhrases;
};

struct Correction {
    std::string input;
    std::string previousOutput;
    std::string correctedTo;
};

class AdaptivePromptBuilder {
public:
    AdaptivePromptBuilder();
    ~AdaptivePromptBuilder();

    std::string buildPrompt(const std::string& rawTranscript,
                            const std::string& domain,
                            const UserProfile& profile,
                            const std::vector<Correction>& examples) const;

    static std::string detectDomain(const std::string& windowTitle);

private:
    std::string buildDomainInstructions(const std::string& domain) const;
    std::string buildUserStyleInstructions(const UserProfile& profile) const;
    std::string buildFewShotExamples(const std::vector<Correction>& examples, std::size_t maxExamples) const;
    std::string trimToTokenBudget(std::string prompt, std::size_t maxTokens) const;
    std::string normalizeWhitespace(const std::string& input) const;
};

} // namespace flowdictate::adaptive
