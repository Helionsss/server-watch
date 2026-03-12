#pragma once

#include <cstdint>
#include <chrono>

namespace serverwatch {

struct UptimeMetrics {
    uint64_t uptime_seconds;
    double uptime_percent;
};

class UptimeCollector {
public:
    UptimeCollector();
    UptimeMetrics collect();

private:
    std::chrono::steady_clock::time_point start_time_;
};

}
