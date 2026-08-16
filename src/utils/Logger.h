#pragma once

#include <memory>
#include <string>

namespace flowdictate::utils {

class Logger {
public:
    Logger();
    ~Logger();

    static Logger& instance();
    void info(const std::string& message) const;
    void warn(const std::string& message) const;
    void error(const std::string& message) const;
};

} // namespace flowdictate::utils
