#pragma once

#include "cpu_collector.hpp"
#include "ram_collector.hpp"
#include "disk_collector.hpp"
#include "uptime_collector.hpp"
#include "process_collector.hpp"
#include "alert_manager.hpp"
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>

namespace serverwatch {

struct AllMetrics {
    CpuMetrics cpu;
    RamMetrics ram;
    DiskMetrics disk;
    UptimeMetrics uptime;
    ProcessMetrics processes;
    std::chrono::system_clock::time_point timestamp;
};

class MetricsService {
public:
    MetricsService();
    ~MetricsService();
    
    void start(std::chrono::seconds interval = std::chrono::seconds(5));
    void stop();
    
    AllMetrics get_latest_metrics() const;
    
    void set_alert_thresholds(const ThresholdConfig& config);
    void set_alert_callback(AlertCallback callback);
    
    bool is_running() const;

private:
    void collection_loop();
    void collect_and_check();
    
    CpuCollector cpu_collector_;
    RamCollector ram_collector_;
    DiskCollector disk_collector_;
    UptimeCollector uptime_collector_;
    ProcessCollector process_collector_;
    AlertManager alert_manager_;
    
    mutable std::mutex metrics_mutex_;
    AllMetrics latest_metrics_;
    
    std::atomic<bool> running_;
    std::thread collection_thread_;
    std::chrono::seconds collection_interval_;
};

}
