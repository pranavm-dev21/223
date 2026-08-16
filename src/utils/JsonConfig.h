#pragma once

#include <string>

namespace flowdictate::utils {

class JsonConfig {
public:
    JsonConfig();
    ~JsonConfig();

    bool loadFromFile(const std::string& path);
    bool saveToFile(const std::string& path) const;
    std::string value(const std::string& key, const std::string& defaultValue = {}) const;
};

} // namespace flowdictate::utils
