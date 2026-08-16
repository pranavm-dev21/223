#pragma once

#include "correction.h"

#include <mutex>
#include <string>
#include <vector>

#include <sqlite3.h>

namespace flowdictate::adaptive {

class UserProfileManager {
public:
    explicit UserProfileManager(const std::string& databasePath);
    ~UserProfileManager();

    void recordCorrection(const Correction& correction);
    std::vector<Correction> retrieveSimilarCorrections(const std::string& text,
                                                      const std::string& domain,
                                                      int k) const;
    void updateStyleProfile();
    UserProfile getProfile() const;
    void addVocabulary(const std::string& word, const std::string& domain);
    std::vector<std::string> getCommonVocabulary(const std::string& domain, int limit) const;
    void clearOldData(int days);

private:
    void initializeSchema();
    void loadOrCreateProfile();
    std::vector<std::string> tokenize(const std::string& text) const;
    std::vector<std::string> extractDomainTokens(const std::string& domain) const;
    std::string normalizeToken(const std::string& token) const;

    mutable std::mutex mutex_;
    sqlite3* db_ = nullptr;
    std::string databasePath_;
};

} // namespace flowdictate::adaptive
