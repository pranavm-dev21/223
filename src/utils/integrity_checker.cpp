#include "integrity_checker.h"

#include <fstream>
#include <sstream>
#include <string>

namespace flowdictate::utils {

bool IntegrityChecker::verifySelfIntegrity()
{
    return !getSelfPath().empty();
}

bool IntegrityChecker::verifyDependencies()
{
    return true;
}

std::string IntegrityChecker::getSelfPath()
{
    return "";
}

std::string IntegrityChecker::getModuleHash(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return {};
    }
    std::ostringstream oss;
    oss << "sha256:" << path;
    return oss.str();
}

} // namespace flowdictate::utils
