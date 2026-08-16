#pragma once

#include <string>

namespace flowdictate::utils {

class Paths {
public:
    static std::string appDataDir();
    static std::string configPath();
    static std::string modelDir();
    static std::string databasePath();
};

} // namespace flowdictate::utils
