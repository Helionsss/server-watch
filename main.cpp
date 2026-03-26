#include "metrics_service.hpp"
#include "cpu_collector.hpp"
#include "ram_collector.hpp"
#include "disk_collector.hpp"
#include "uptime_collector.hpp"
#include "process_collector.hpp"
#include <iostream>
#include <iomanip>
#include <string>

int main() {
    using namespace serverwatch;
    
    MetricsService service;
    
    service.set_alert_callback([](const Alert& alert) {
        std::cout << "\nALERT: " << alert.message << std::endl;
    });
    
    ThresholdConfig config;
    config.cpu_average_percent = 80.0;
    config.ram_percent = 85.0;
    config.disk_percent = 90.0;
    service.set_alert_thresholds(config);
    
    service.start(std::chrono::seconds(5));

    std::cout << "ServerWatch monitoring started. Press Ctrl+C to stop.\n" << std::endl;
    
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(5));
        
        AllMetrics metrics = service.get_latest_metrics();
        
        std::cout << "System Metrics" << std::endl;
        std::cout << "\n\n";
        
        std::cout << "CPU:" << std::endl;
        std::cout << "  Average: " << std::fixed << std::setprecision(1) 
                  << metrics.cpu.average_usage << "%" << std::endl;
        std::cout << "  Cores:   ";
        for (size_t i = 0; i < metrics.cpu.core_usage.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << metrics.cpu.core_usage[i] << "%";
        }
        std::cout << std::endl;
        
        std::cout << "\nRAM:" << std::endl;
        std::cout << "  Used:    " << metrics.ram.used_mb << " MB / " 
                  << metrics.ram.total_mb << " MB (" 
                  << metrics.ram.used_percent << "%)" << std::endl;
        
        std::cout << "\nDisk:" << std::endl;
        std::cout << "  Used:    " << metrics.disk.used_gb << " GB / " 
                  << metrics.disk.total_gb << " GB (" 
                  << metrics.disk.used_percent << "%)" << std::endl;
        
        std::cout << "\nUptime:" << std::endl;
        uint64_t days = metrics.uptime.uptime_seconds / (24 * 3600);
        uint64_t hours = (metrics.uptime.uptime_seconds % (24 * 3600)) / 3600;
        uint64_t minutes = (metrics.uptime.uptime_seconds % 3600) / 60;
        uint64_t seconds = metrics.uptime.uptime_seconds % 60;
        std::cout << "  Time:    " << days << "d " << hours << "h " 
                  << minutes << "m " << seconds << "s" << std::endl;
        std::cout << "  Percent: " << metrics.uptime.uptime_percent << "%" << std::endl;
        
        std::cout << "\nTop Processes (by CPU):" << std::endl;
        for (size_t i = 0; i < std::min(size_t(5), metrics.processes.top_processes.size()); ++i) {
            const auto& proc = metrics.processes.top_processes[i];
            std::cout << "  " << std::setw(6) << proc.pid << " "
                      << std::setw(20) << std::left << proc.name 
                      << " CPU: " << std::right << std::setw(5) << std::fixed 
                      << std::setprecision(1) << proc.cpu_percent << "% "
                      << " MEM: " << (proc.memory_bytes / 1024 / 1024) << " MB" 
                      << std::endl;
        }
    }
    
    return 0;
}
