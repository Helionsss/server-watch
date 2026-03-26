#pragma once

#include <string>
#include <functional>
#include <optional>
#include <mutex>

namespace serverwatch {

enum class MetricType {
    CPU_AVERAGE,
    CPU_CORE,
    RAM_PERCENT,
    RAM_MB,
    DISK_PERCENT,
    DISK_GB
};

struct Alert {
    MetricType metric_type;
    std::string message;
    double value;
    double threshold;
};

using AlertCallback = std::function<void(const Alert&)>;

struct ThresholdConfig {
    std::optional<double> cpu_average_percent;
    std::optional<double> cpu_core_percent;
    std::optional<double> ram_percent;
    std::optional<uint64_t> ram_mb;
    std::optional<double> disk_percent;
    std::optional<uint64_t> disk_gb;
};

class AlertManager {
public:
    void set_thresholds(const ThresholdConfig& config);
    void set_callback(AlertCallback callback);
    
    void check_cpu_average(double value);
    void check_cpu_core(size_t core_id, double value);
    void check_ram_percent(double value);
    void check_ram_mb(uint64_t value);
    void check_disk_percent(double value);
    void check_disk_gb(uint64_t value);

private:
    void trigger_alert(const Alert& alert);
    
    ThresholdConfig thresholds_;
    AlertCallback callback_;
    std::mutex mutex_;
};

}
