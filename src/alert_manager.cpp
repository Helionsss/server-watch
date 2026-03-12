#include "alert_manager.hpp"
#include <sstream>

namespace serverwatch {

void AlertManager::set_thresholds(const ThresholdConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    thresholds_ = config;
}

void AlertManager::set_callback(AlertCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    callback_ = callback;
}

void AlertManager::check_cpu_average(double value) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (thresholds_.cpu_average_percent.has_value() && 
        value > thresholds_.cpu_average_percent.value()) {
        
        Alert alert;
        alert.metric_type = MetricType::CPU_AVERAGE;
        alert.value = value;
        alert.threshold = thresholds_.cpu_average_percent.value();
        
        std::ostringstream msg;
        msg << "CPU average usage " << value << "% exceeds threshold " 
            << alert.threshold << "%";
        alert.message = msg.str();
        
        trigger_alert(alert);
    }
}

void AlertManager::check_cpu_core(size_t core_id, double value) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (thresholds_.cpu_core_percent.has_value() && 
        value > thresholds_.cpu_core_percent.value()) {
        
        Alert alert;
        alert.metric_type = MetricType::CPU_CORE;
        alert.value = value;
        alert.threshold = thresholds_.cpu_core_percent.value();
        
        std::ostringstream msg;
        msg << "CPU core " << core_id << " usage " << value 
            << "% exceeds threshold " << alert.threshold << "%";
        alert.message = msg.str();
        
        trigger_alert(alert);
    }
}

void AlertManager::check_ram_percent(double value) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (thresholds_.ram_percent.has_value() && 
        value > thresholds_.ram_percent.value()) {
        
        Alert alert;
        alert.metric_type = MetricType::RAM_PERCENT;
        alert.value = value;
        alert.threshold = thresholds_.ram_percent.value();
        
        std::ostringstream msg;
        msg << "RAM usage " << value << "% exceeds threshold " 
            << alert.threshold << "%";
        alert.message = msg.str();
        
        trigger_alert(alert);
    }
}

void AlertManager::check_ram_mb(uint64_t value) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (thresholds_.ram_mb.has_value() && 
        value > thresholds_.ram_mb.value()) {
        
        Alert alert;
        alert.metric_type = MetricType::RAM_MB;
        alert.value = static_cast<double>(value);
        alert.threshold = static_cast<double>(thresholds_.ram_mb.value());
        
        std::ostringstream msg;
        msg << "RAM usage " << value << " MB exceeds threshold " 
            << thresholds_.ram_mb.value() << " MB";
        alert.message = msg.str();
        
        trigger_alert(alert);
    }
}

void AlertManager::check_disk_percent(double value) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (thresholds_.disk_percent.has_value() && 
        value > thresholds_.disk_percent.value()) {
        
        Alert alert;
        alert.metric_type = MetricType::DISK_PERCENT;
        alert.value = value;
        alert.threshold = thresholds_.disk_percent.value();
        
        std::ostringstream msg;
        msg << "Disk usage " << value << "% exceeds threshold " 
            << alert.threshold << "%";
        alert.message = msg.str();
        
        trigger_alert(alert);
    }
}

void AlertManager::check_disk_gb(uint64_t value) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (thresholds_.disk_gb.has_value() && 
        value > thresholds_.disk_gb.value()) {
        
        Alert alert;
        alert.metric_type = MetricType::DISK_GB;
        alert.value = static_cast<double>(value);
        alert.threshold = static_cast<double>(thresholds_.disk_gb.value());
        
        std::ostringstream msg;
        msg << "Disk usage " << value << " GB exceeds threshold " 
            << thresholds_.disk_gb.value() << " GB";
        alert.message = msg.str();
        
        trigger_alert(alert);
    }
}

void AlertManager::trigger_alert(const Alert& alert) {
    if (callback_) {
        callback_(alert);
    }
}

}
