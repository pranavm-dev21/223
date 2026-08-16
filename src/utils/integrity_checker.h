#pragma once

#include <string>

namespace flowdictate::utils {

class IntegrityChecker {
public:
    static bool verifySelfIntegrity();
    static bool verifyDependencies();

private:
    static std::string getSelfPath();
    static std::string getModuleHash(const std::string& path);
};

} // namespace flowdictate::utils
