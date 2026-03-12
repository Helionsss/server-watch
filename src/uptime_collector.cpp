#include "uptime_collector.hpp"
#include <sys/sysctl.h>
#include <sys/time.h>

namespace serverwatch {

UptimeCollector::UptimeCollector() 
    : start_time_(std::chrono::steady_clock::now()) {
}

UptimeMetrics UptimeCollector::collect() {
    UptimeMetrics metrics{};
    
    struct timeval boottime;
    size_t len = sizeof(boottime);
    int mib[2] = {CTL_KERN, KERN_BOOTTIME};
    
    if (sysctl(mib, 2, &boottime, &len, nullptr, 0) != 0) {
        return metrics;
    }
    
    auto now = std::chrono::system_clock::now();
    auto boot_time_point = std::chrono::system_clock::from_time_t(boottime.tv_sec);
    
    auto uptime_duration = std::chrono::duration_cast<std::chrono::seconds>(
        now - boot_time_point);
    
    metrics.uptime_seconds = uptime_duration.count();
    
    auto tracking_duration = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now() - start_time_);
    
    uint64_t tracking_seconds = tracking_duration.count();
    
    if (tracking_seconds > 0) {
        if (metrics.uptime_seconds >= tracking_seconds) {
            metrics.uptime_percent = 100.0;
        } else {
            metrics.uptime_percent = (static_cast<double>(metrics.uptime_seconds) / 
                                     static_cast<double>(tracking_seconds)) * 100.0;
        }
    } else {
        metrics.uptime_percent = 100.0;
    }
    
    return metrics;
}

}
