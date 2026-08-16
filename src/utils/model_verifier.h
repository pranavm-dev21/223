#pragma once

#include <string>
#include <vector>

namespace flowdictate::utils {

struct ModelHash {
    std::string name;
    std::string sha256;
};

class ModelVerifier {
public:
    static std::string computeSha256(const std::string& filePath);
    static bool verifyModel(const std::string& filePath, const std::string& expectedSha256);
    static std::vector<ModelHash> knownModels();
    static void secureZero(void* ptr, std::size_t len) noexcept;
};

} // namespace flowdictate::utils
