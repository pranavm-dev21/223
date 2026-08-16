#include "user_profile_manager.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace flowdictate::adaptive {
namespace {

std::string lowercase(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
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

std::vector<std::string> splitWords(const std::string& text)
{
    std::istringstream stream(text);
    std::vector<std::string> tokens;
    std::string token;
    while (stream >> token) {
        token = trim(token);
        if (!token.empty()) {
            tokens.push_back(lowercase(token));
        }
    }
    return tokens;
}

std::string sqlQuote(const std::string& value)
{
    std::string escaped;
    escaped.reserve(value.size() * 2);
    for (char ch : value) {
        if (ch == '\'') {
            escaped += "''";
        } else {
            escaped += ch;
        }
    }
    return escaped;
}

double nowSeconds()
{
    using namespace std::chrono;
    return static_cast<double>(duration_cast<seconds>(system_clock::now().time_since_epoch()).count());
}

} // namespace

UserProfileManager::UserProfileManager(const std::string& databasePath)
    : databasePath_(databasePath)
{
    if (sqlite3_open(databasePath_.c_str(), &db_) != SQLITE_OK) {
        throw std::runtime_error("Unable to open SQLite database: " + databasePath_);
    }
    initializeSchema();
    loadOrCreateProfile();
}

UserProfileManager::~UserProfileManager()
{
    if (db_ != nullptr) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

void UserProfileManager::initializeSchema()
{
    std::lock_guard<std::mutex> lock(mutex_);

    const char* correctionsSql =
        "CREATE TABLE IF NOT EXISTS corrections ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "raw_transcript TEXT NOT NULL,"
        "model_output TEXT NOT NULL,"
        "user_correction TEXT NOT NULL,"
        "context_window TEXT,"
        "domain TEXT NOT NULL DEFAULT 'general',"
        "confidence REAL DEFAULT 0.0,"
        "timestamp INTEGER NOT NULL DEFAULT (strftime('%s','now'))"
        ");";

    const char* profileSql =
        "CREATE TABLE IF NOT EXISTS user_profile ("
        "id INTEGER PRIMARY KEY CHECK(id = 1),"
        "formality_level TEXT DEFAULT 'balanced',"
        "prefers_contractions INTEGER DEFAULT 1,"
        "prefers_oxford_comma INTEGER DEFAULT 1,"
        "capitalize_acronyms INTEGER DEFAULT 1,"
        "common_jargon TEXT DEFAULT '',"
        "banned_phrases TEXT DEFAULT '',"
        "active_domain TEXT DEFAULT 'general'"
        ");";

    const char* vocabularySql =
        "CREATE TABLE IF NOT EXISTS vocabulary ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "word TEXT NOT NULL,"
        "domain TEXT NOT NULL DEFAULT 'general',"
        "count INTEGER NOT NULL DEFAULT 1,"
        "last_seen INTEGER NOT NULL DEFAULT (strftime('%s','now'))"
        ");";

    const char* patternsSql =
        "CREATE TABLE IF NOT EXISTS style_patterns ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "pattern TEXT NOT NULL,"
        "domain TEXT NOT NULL DEFAULT 'general',"
        "score REAL DEFAULT 0.0"
        ");";

    sqlite3_exec(db_, correctionsSql, nullptr, nullptr, nullptr);
    sqlite3_exec(db_, profileSql, nullptr, nullptr, nullptr);
    sqlite3_exec(db_, vocabularySql, nullptr, nullptr, nullptr);
    sqlite3_exec(db_, patternsSql, nullptr, nullptr, nullptr);
}

void UserProfileManager::loadOrCreateProfile()
{
    const char* checkSql = "SELECT COUNT(*) FROM user_profile;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, checkSql, -1, &stmt, nullptr) != SQLITE_OK) {
        return;
    }

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        if (sqlite3_column_int(stmt, 0) == 0) {
            const char* insertSql =
                "INSERT INTO user_profile (formality_level, prefers_contractions, prefers_oxford_comma, capitalize_acronyms, common_jargon, banned_phrases, active_domain) "
                "VALUES ('balanced', 1, 1, 1, '', '', 'general');";
            sqlite3_exec(db_, insertSql, nullptr, nullptr, nullptr);
        }
    }
    sqlite3_finalize(stmt);
}

void UserProfileManager::recordCorrection(const Correction& correction)
{
    std::lock_guard<std::mutex> lock(mutex_);

    const std::string raw = sqlQuote(correction.rawTranscript);
    const std::string modelOutput = sqlQuote(correction.modelOutput);
    const std::string userCorrection = sqlQuote(correction.userCorrection);
    const std::string context = sqlQuote(correction.contextWindow);
    const std::string domain = sqlQuote(correction.domain.empty() ? "general" : correction.domain);
    const std::string ts = std::to_string(correction.timestamp != 0 ? correction.timestamp : static_cast<long long>(nowSeconds()));
    const std::string confidence = std::to_string(correction.confidence);

    std::string sql =
        "INSERT INTO corrections (raw_transcript, model_output, user_correction, context_window, domain, confidence, timestamp) "
        "VALUES ('" + raw + "', '" + modelOutput + "', '" + userCorrection + "', '" + context + "', '" + domain + "', " + confidence + ", " + ts + ");";

    sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, nullptr);

    for (const auto& word : tokenize(correction.userCorrection)) {
        addVocabulary(word, correction.domain);
    }
}

std::vector<Correction> UserProfileManager::retrieveSimilarCorrections(const std::string& text,
                                                                      const std::string& domain,
                                                                      int k) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Correction> results;

    const std::vector<std::string> tokens = tokenize(text);
    if (tokens.empty()) {
        return results;
    }

    const std::string domainFilter = domain.empty() ? "general" : domain;
    std::string sql =
        "SELECT id, raw_transcript, model_output, user_correction, context_window, domain, confidence, timestamp "
        "FROM corrections WHERE domain = '" + sqlQuote(domainFilter) + "' OR domain = 'general' ORDER BY timestamp DESC LIMIT 200;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return results;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Correction c;
        c.id = sqlite3_column_int64(stmt, 0);
        c.rawTranscript = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        c.modelOutput = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        c.userCorrection = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        c.contextWindow = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        c.domain = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        c.confidence = static_cast<float>(sqlite3_column_double(stmt, 6));
        c.timestamp = static_cast<std::time_t>(sqlite3_column_int64(stmt, 7));

        const std::vector<std::string> candidateTokens = tokenize(c.userCorrection + " " + c.modelOutput + " " + c.rawTranscript);
        double overlap = 0.0;
        for (const auto& token : tokens) {
            if (std::find(candidateTokens.begin(), candidateTokens.end(), token) != candidateTokens.end()) {
                overlap += 1.0;
            }
        }

        const auto ageSeconds = std::max(0.0, nowSeconds() - static_cast<double>(c.timestamp));
        const double recencyWeight = std::exp(-ageSeconds / 86400.0);
        const double domainBoost = (c.domain == domainFilter) ? 1.5 : 1.0;
        const double score = overlap * 2.0 + c.confidence + recencyWeight * 2.0 + domainBoost;
        if (score > 0.0) {
            c.confidence = static_cast<float>(score);
            results.push_back(c);
        }
    }
    sqlite3_finalize(stmt);

    std::sort(results.begin(), results.end(), [](const Correction& a, const Correction& b) {
        return a.confidence > b.confidence;
    });

    if (results.size() > static_cast<std::size_t>(k > 0 ? k : 3)) {
        results.resize(static_cast<std::size_t>(k > 0 ? k : 3));
    }

    return results;
}

void UserProfileManager::updateStyleProfile()
{
    std::lock_guard<std::mutex> lock(mutex_);

    std::unordered_map<std::string, int> vocabCounts;
    std::unordered_map<std::string, int> domainCounts;

    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT word, domain, count FROM vocabulary;";
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* word = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        const char* domain = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        const int count = sqlite3_column_int(stmt, 2);
        if (word != nullptr && domain != nullptr) {
            vocabCounts[std::string(word)] += count;
            domainCounts[std::string(domain)] += count;
        }
    }
    sqlite3_finalize(stmt);

    std::vector<std::pair<std::string, int>> vocabSorted(vocabCounts.begin(), vocabCounts.end());
    std::sort(vocabSorted.begin(), vocabSorted.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    UserProfile profile;
    profile.formalityLevel = "balanced";
    profile.prefersContractions = true;
    profile.prefersOxfordComma = true;
    profile.capitalizeAcronyms = true;
    profile.activeDomain = "general";

    for (const auto& item : vocabSorted) {
        if (profile.commonJargon.size() < 8) {
            profile.commonJargon.push_back(item.first);
        }
    }

    if (!domainCounts.empty()) {
        auto bestDomain = std::max_element(domainCounts.begin(), domainCounts.end(),
                                           [](const auto& a, const auto& b) { return a.second < b.second; });
        profile.activeDomain = bestDomain->first;
    }

    std::string jargon = "";
    for (std::size_t i = 0; i < profile.commonJargon.size(); ++i) {
        if (i > 0) {
            jargon += ",";
        }
        jargon += profile.commonJargon[i];
    }

    std::string sqlUpdate =
        "UPDATE user_profile SET formality_level = '" + profile.formalityLevel + "', "
        "prefers_contractions = 1, prefers_oxford_comma = 1, capitalize_acronyms = 1, "
        "common_jargon = '" + sqlQuote(jargon) + "', active_domain = '" + sqlQuote(profile.activeDomain) + "' WHERE id = 1;";

    sqlite3_exec(db_, sqlUpdate.c_str(), nullptr, nullptr, nullptr);
}

UserProfile UserProfileManager::getProfile() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    UserProfile profile;

    const char* sql = "SELECT formality_level, prefers_contractions, prefers_oxford_comma, capitalize_acronyms, common_jargon, banned_phrases, active_domain FROM user_profile WHERE id = 1;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return profile;
    }

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        profile.formalityLevel = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        profile.prefersContractions = sqlite3_column_int(stmt, 1) != 0;
        profile.prefersOxfordComma = sqlite3_column_int(stmt, 2) != 0;
        profile.capitalizeAcronyms = sqlite3_column_int(stmt, 3) != 0;

        const char* jargonText = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        if (jargonText != nullptr) {
            std::string jargon = jargonText;
            if (!jargon.empty()) {
                profile.commonJargon = splitWords(jargon);
            }
        }

        const char* bannedText = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        if (bannedText != nullptr) {
            std::string banned = bannedText;
            if (!banned.empty()) {
                profile.bannedPhrases = splitWords(banned);
            }
        }

        const char* activeDomain = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
        if (activeDomain != nullptr) {
            profile.activeDomain = activeDomain;
        }
    }
    sqlite3_finalize(stmt);

    return profile;
}

void UserProfileManager::addVocabulary(const std::string& word, const std::string& domain)
{
    std::lock_guard<std::mutex> lock(mutex_);
    const std::string normalized = normalizeToken(word);
    if (normalized.empty()) {
        return;
    }

    const std::string domainName = domain.empty() ? "general" : domain;
    std::string sql = "SELECT id, count FROM vocabulary WHERE word = '" + sqlQuote(normalized) + "' AND domain = '" + sqlQuote(domainName) + "';";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return;
    }

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const int id = sqlite3_column_int(stmt, 0);
        const int count = sqlite3_column_int(stmt, 1);
        sqlite3_finalize(stmt);
        std::string update = "UPDATE vocabulary SET count = " + std::to_string(count + 1) + ", last_seen = strftime('%s','now') WHERE id = " + std::to_string(id) + ";";
        sqlite3_exec(db_, update.c_str(), nullptr, nullptr, nullptr);
        return;
    }
    sqlite3_finalize(stmt);

    std::string insert =
        "INSERT INTO vocabulary (word, domain, count, last_seen) VALUES ('" + sqlQuote(normalized) + "', '" + sqlQuote(domainName) + "', 1, strftime('%s','now'));";
    sqlite3_exec(db_, insert.c_str(), nullptr, nullptr, nullptr);
}

std::vector<std::string> UserProfileManager::getCommonVocabulary(const std::string& domain, int limit) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> result;

    std::string sql =
        "SELECT word FROM vocabulary WHERE domain = '" + sqlQuote(domain.empty() ? "general" : domain) + "' ORDER BY count DESC, last_seen DESC LIMIT " + std::to_string(std::max(1, limit)) + ";";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return result;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const unsigned char* text = sqlite3_column_text(stmt, 0);
        if (text != nullptr) {
            result.emplace_back(reinterpret_cast<const char*>(text));
        }
    }
    sqlite3_finalize(stmt);
    return result;
}

void UserProfileManager::clearOldData(int days)
{
    std::lock_guard<std::mutex> lock(mutex_);
    const long long cutoff = static_cast<long long>(nowSeconds()) - (days * 86400LL);
    std::string sql = "DELETE FROM corrections WHERE timestamp < " + std::to_string(cutoff) + ";";
    sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, nullptr);
}

std::vector<std::string> UserProfileManager::tokenize(const std::string& text) const
{
    std::vector<std::string> tokens;
    for (const auto& token : splitWords(text)) {
        const std::string normalized = normalizeToken(token);
        if (!normalized.empty()) {
            tokens.push_back(normalized);
        }
    }
    return tokens;
}

std::vector<std::string> UserProfileManager::extractDomainTokens(const std::string& domain) const
{
    return splitWords(domain);
}

std::string UserProfileManager::normalizeToken(const std::string& token) const
{
    std::string result = trim(token);
    if (result.empty()) {
        return {};
    }

    result = lowercase(result);
    while (!result.empty() && !std::isalnum(static_cast<unsigned char>(result.front()))) {
        result.erase(result.begin());
    }
    while (!result.empty() && !std::isalnum(static_cast<unsigned char>(result.back()))) {
        result.pop_back();
    }
    return result;
}

} // namespace flowdictate::adaptive
