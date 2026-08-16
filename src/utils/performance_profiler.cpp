#include "performance_profiler.h"

#include <algorithm>
#include <spdlog/spdlog.h>

namespace flowdictate::utils {

PerformanceProfiler& PerformanceProfiler::instance()
{
    static PerformanceProfiler profiler;
    return profiler;
}

void PerformanceProfiler::startTimer(const std::string& name)
{
    timers_[name] = std::chrono::high_resolution_clock::now();
}

void PerformanceProfiler::endTimer(const std::string& name)
{
    const auto it = timers_.find(name);
    if (it == timers_.end()) {
        return;
    }

    const auto elapsed = std::chrono::high_resolution_clock::now() - it->second;
    const double ms = std::chrono::duration<double, std::milli>(elapsed).count();

    auto& metric = metrics_[name];
    metric.totalMs += ms;
    metric.count += 1;
    metric.minMs = std::min(metric.minMs, ms);
    metric.maxMs = std::max(metric.maxMs, ms);
}

void PerformanceProfiler::logSummary() const
{
    spdlog::info("=== FlowDictate performance summary ===");
    for (const auto& [name, metric] : metrics_) {
        const double avg = metric.count > 0 ? metric.totalMs / metric.count : 0.0;
        spdlog::info("{}: avg={:.1f}ms min={:.1f}ms max={:.1f}ms n={}", name, avg, metric.minMs, metric.maxMs, metric.count);
    }
}

} // namespace flowdictate::utils
