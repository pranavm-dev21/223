#include "adaptive_prompt_builder.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <string_view>

namespace flowdictate::adaptive {
namespace {

std::string lower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

std::string trim(const std::string& value)
{
    const auto begin = value.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return {};
    }
    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

std::string formatStyleValue(const std::string& value)
{
    if (value.empty()) {
        return "balanced";
    }
    return value;
}

} // namespace

AdaptivePromptBuilder::AdaptivePromptBuilder() = default;
AdaptivePromptBuilder::~AdaptivePromptBuilder() = default;

std::string AdaptivePromptBuilder::buildPrompt(const std::string& rawTranscript,
                                              const std::string& domain,
                                              const UserProfile& profile,
                                              const std::vector<Correction>& examples) const
{
    std::string transcript = normalizeWhitespace(rawTranscript);
    if (transcript.empty()) {
        transcript = "[empty transcript]";
    }

    const std::string resolvedDomain = domain.empty() ? detectDomain(transcript) : domain;
    std::string prompt;
    prompt += "System: Rewrite the transcript into polished text for the user. Preserve meaning and fix errors.\n";
    prompt += buildDomainInstructions(resolvedDomain);
    prompt += buildUserStyleInstructions(profile);

    if (!profile.jargon.empty()) {
        prompt += "Preferred vocabulary: ";
        for (std::size_t i = 0; i < profile.jargon.size(); ++i) {
            if (i > 0) {
                prompt += ", ";
            }
            prompt += profile.jargon[i];
        }
        prompt += ".\n";
    }

    prompt += "Examples:\n";
    prompt += buildFewShotExamples(examples, 3);
    prompt += "Input: " + transcript + "\n";
    prompt += "Output: ";

    return trimToTokenBudget(prompt, 512);
}

std::string AdaptivePromptBuilder::detectDomain(const std::string& windowTitle)
{
    const std::string text = lower(windowTitle);

    if (text.find("github") != std::string::npos || text.find("code") != std::string::npos ||
        text.find("terminal") != std::string::npos || text.find("commit") != std::string::npos ||
        text.find("ide") != std::string::npos || text.find("visual studio") != std::string::npos ||
        text.find("editor") != std::string::npos || text.find("debug") != std::string::npos) {
        return "coding";
    }
    if (text.find("mail") != std::string::npos || text.find("gmail") != std::string::npos ||
        text.find("outlook") != std::string::npos || text.find("email") != std::string::npos ||
        text.find("calendar") != std::string::npos) {
        return "email";
    }
    if (text.find("slack") != std::string::npos || text.find("discord") != std::string::npos ||
        text.find("chat") != std::string::npos || text.find("message") != std::string::npos ||
        text.find("text") != std::string::npos) {
        return "messaging";
    }
    if (text.find("medical") != std::string::npos || text.find("clinic") != std::string::npos ||
        text.find("patient") != std::string::npos || text.find("prescription") != std::string::npos ||
        text.find("diagnosis") != std::string::npos) {
        return "medical";
    }
    if (text.find("law") != std::string::npos || text.find("legal") != std::string::npos ||
        text.find("contract") != std::string::npos || text.find("case") != std::string::npos ||
        text.find("court") != std::string::npos) {
        return "legal";
    }

    return "general";
}

std::string AdaptivePromptBuilder::buildDomainInstructions(const std::string& domain) const
{
    const std::string normalized = lower(trim(domain));

    if (normalized == "coding") {
        return "Domain: coding. Preserve code syntax, variable names, quotes, and exact APIs. Keep punctuation precise and do not add prose around code snippets.\n";
    }
    if (normalized == "email") {
        return "Domain: email. Write polished professional emails with clear subject tone, formal greetings, and concise CTA phrasing.\n";
    }
    if (normalized == "messaging") {
        return "Domain: messaging. Keep it natural, brief, friendly, and conversational. Do not over-formalize.\n";
    }
    if (normalized == "medical") {
        return "Domain: medical. Prefer precise, non-ambiguous wording. Preserve patient safety context and avoid speculative claims.\n";
    }
    if (normalized == "legal") {
        return "Domain: legal. Keep wording precise, formal, and neutral. Preserve contractual meaning and avoid hedging.\n";
    }

    return "Domain: general. Clean grammar, preserve meaning, and keep the tone natural and clear.\n";
}

std::string AdaptivePromptBuilder::buildUserStyleInstructions(const UserProfile& profile) const
{
    std::string instructions;
    instructions += "Style constraints:\n";
    instructions += "- Formality: " + formatStyleValue(profile.formality) + "\n";
    instructions += "- Contractions: " + std::string(profile.useContractions ? "allowed" : "avoid") + "\n";
    instructions += "- Oxford comma: " + std::string(profile.useOxfordComma ? "enabled" : "disabled") + "\n";
    instructions += "- Capitalization: " + std::string(profile.capitalizeProperNouns ? "capitalize proper nouns" : "preserve original casing") + "\n";

    if (!profile.preferredPhrases.empty()) {
        instructions += "- Preferred phrases: ";
        for (std::size_t i = 0; i < profile.preferredPhrases.size(); ++i) {
            if (i > 0) {
                instructions += ", ";
            }
            instructions += profile.preferredPhrases[i];
        }
        instructions += "\n";
    }

    return instructions;
}

std::string AdaptivePromptBuilder::buildFewShotExamples(const std::vector<Correction>& examples, std::size_t maxExamples) const
{
    if (examples.empty()) {
        return "No prior examples.\n";
    }

    std::size_t count = std::min<std::size_t>(examples.size(), maxExamples);
    std::string output;
    for (std::size_t i = 0; i < count; ++i) {
        const auto& c = examples[i];
        output += "Input: " + c.input + "\n";
        output += "Previous Output: " + c.previousOutput + "\n";
        output += "User Corrected To: " + c.correctedTo + "\n\n";
    }
    return output;
}

std::string AdaptivePromptBuilder::trimToTokenBudget(std::string prompt, std::size_t maxTokens) const
{
    const std::size_t estimatedTokens = std::max<std::size_t>(1, prompt.size() / 4);
    if (estimatedTokens <= maxTokens) {
        return prompt;
    }

    std::string trimmed = prompt;
    const std::size_t targetLength = maxTokens * 4;
    if (trimmed.size() > targetLength) {
        trimmed = trimmed.substr(0, targetLength);
    }
    return trim(trimmed);
}

std::string AdaptivePromptBuilder::normalizeWhitespace(const std::string& input) const
{
    std::istringstream stream(input);
    std::string word;
    std::string result;
    bool first = true;

    while (stream >> word) {
        if (!first) {
            result += " ";
        }
        result += word;
        first = false;
    }

    return trim(result);
}

} // namespace flowdictate::adaptive
