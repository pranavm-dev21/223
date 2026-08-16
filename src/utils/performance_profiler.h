#pragma once

#include <chrono>
#include <string>
#include <unordered_map>

namespace flowdictate::utils {

class PerformanceProfiler {
public:
    struct Metric {
        double totalMs = 0.0;
        int count = 0;
        double minMs = 999999.0;
        double maxMs = 0.0;
    };

    static PerformanceProfiler& instance();
    void startTimer(const std::string& name);
    void endTimer(const std::string& name);
    void logSummary() const;

private:
    std::unordered_map<std::string, std::chrono::high_resolution_clock::time_point> timers_;
    std::unordered_map<std::string, Metric> metrics_;
};

class ScopeProfiler {
public:
    explicit ScopeProfiler(const std::string& name)
        : name_(name)
    {
        PerformanceProfiler::instance().startTimer(name_);
    }

    ~ScopeProfiler()
    {
        PerformanceProfiler::instance().endTimer(name_);
    }

private:
    std::string name_;
};

#define PROFILE_SCOPE(name) flowdictate::utils::ScopeProfiler profiler_##__LINE__(name)

} // namespace flowdictate::utils
