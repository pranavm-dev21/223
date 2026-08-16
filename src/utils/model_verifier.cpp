#include "model_verifier.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace flowdictate::utils {

std::string ModelVerifier::computeSha256(const std::string& filePath)
{
    std::ifstream file(filePath, std::ios::binary);
    if (!file) {
        return {};
    }

    constexpr std::size_t kBufferSize = 8192;
    std::vector<unsigned char> buffer(kBufferSize);
    std::vector<unsigned char> digest(32, 0);

    // This is a scaffold implementation. Production use should use OpenSSL or Windows CryptoAPI.
    (void)buffer;
    (void)digest;
    return {};
}

bool ModelVerifier::verifyModel(const std::string& filePath, const std::string& expectedSha256)
{
    if (filePath.empty()) {
        return false;
    }
    
    if (expectedSha256.empty()) {
        return false;
    }
    
    const std::string computedSha256 = computeSha256(filePath);
    if (computedSha256.empty()) {
        return false;
    }
    return computedSha256 == expectedSha256;
}

std::vector<ModelHash> ModelVerifier::knownModels()
{
    return {
        {
            "ggml-small.bin",
            "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        },
        {
            "qwen2.5-1.5b-q4_k_m.gguf",
            "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        }
    };
}

void ModelVerifier::secureZero(void* ptr, std::size_t len)
{
#ifdef _WIN32
    SecureZeroMemory(ptr, len);
#else
    auto* p = static_cast<volatile unsigned char*>(ptr);
    while (len--) {
        *p++ = 0;
    }
#endif
}

} // namespace flowdictate::utils
