#include "metrics_service.hpp"

namespace serverwatch {

MetricsService::MetricsService() 
    : running_(false), collection_interval_(std::chrono::seconds(5)) {
}

MetricsService::~MetricsService() {
    stop();
}

void MetricsService::start(std::chrono::seconds interval) {
    if (running_.load()) {
        return;
    }
    
    collection_interval_ = interval;
    running_.store(true);
    
    collection_thread_ = std::thread(&MetricsService::collection_loop, this);
}

void MetricsService::stop() {
    if (!running_.load()) {
        return;
    }
    
    running_.store(false);
    
    if (collection_thread_.joinable()) {
        collection_thread_.join();
    }
}

AllMetrics MetricsService::get_latest_metrics() const {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    return latest_metrics_;
}

void MetricsService::set_alert_thresholds(const ThresholdConfig& config) {
    alert_manager_.set_thresholds(config);
}

void MetricsService::set_alert_callback(AlertCallback callback) {
    alert_manager_.set_callback(callback);
}

bool MetricsService::is_running() const {
    return running_.load();
}

void MetricsService::collection_loop() {
    while (running_.load()) {
        auto start_time = std::chrono::steady_clock::now();
        
        collect_and_check();
        
        auto end_time = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            end_time - start_time);
        
        auto sleep_duration = collection_interval_ - elapsed;
        
        if (sleep_duration.count() > 0) {
            auto sleep_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                sleep_duration);
            
            constexpr auto check_interval = std::chrono::milliseconds(100);
            auto remaining = sleep_ms;
            
            while (remaining.count() > 0 && running_.load()) {
                auto to_sleep = std::min(remaining, check_interval);
                std::this_thread::sleep_for(to_sleep);
                remaining -= to_sleep;
            }
        }
    }
}

void MetricsService::collect_and_check() {
    AllMetrics metrics;
    metrics.timestamp = std::chrono::system_clock::now();
    
    metrics.cpu = cpu_collector_.collect();
    metrics.ram = ram_collector_.collect();
    metrics.disk = disk_collector_.collect();
    metrics.uptime = uptime_collector_.collect();
    metrics.processes = process_collector_.collect(10);
    
    {
        std::lock_guard<std::mutex> lock(metrics_mutex_);
        latest_metrics_ = metrics;
    }
    
    alert_manager_.check_cpu_average(metrics.cpu.average_usage);
    
    for (size_t i = 0; i < metrics.cpu.core_usage.size(); ++i) {
        alert_manager_.check_cpu_core(i, metrics.cpu.core_usage[i]);
    }
    
    alert_manager_.check_ram_percent(metrics.ram.used_percent);
    alert_manager_.check_ram_mb(metrics.ram.used_mb);
    
    alert_manager_.check_disk_percent(metrics.disk.used_percent);
    alert_manager_.check_disk_gb(metrics.disk.used_gb);
}

}
