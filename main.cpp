#include "metrics_service.hpp"
#include "api_server.hpp"
#include <iostream>
#include <string>
#include <csignal>

std::atomic<bool> g_running(true);

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        g_running = false;
    }
}

int main(int argc, char* argv[]) {
    using namespace serverwatch;
    
    unsigned short port = 8080;
    if (argc > 1) {
        port = static_cast<unsigned short>(std::stoi(argv[1]));
    }
    
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);
    
    MetricsService service;
    
    ThresholdConfig config;
    config.cpu_average_percent = 80.0;
    config.ram_percent = 85.0;
    config.disk_percent = 90.0;
    service.set_alert_thresholds(config);
    
    service.start(std::chrono::seconds(5));
    
    ApiServer api_server(service, port, 4);
    api_server.start();
    
    std::cout << "Server is listening on port " << port << std::endl;
    std::cout << "Endpoints:" << std::endl;
    std::cout << "  GET /api/metrics    - All metrics" << std::endl;
    std::cout << "  GET /api/cpu        - CPU metrics" << std::endl;
    std::cout << "  GET /api/ram        - RAM metrics" << std::endl;
    std::cout << "  GET /api/disk       - Disk metrics" << std::endl;
    std::cout << "  GET /api/uptime     - Uptime metrics" << std::endl;
    std::cout << "  GET /api/processes  - Process metrics" << std::endl;
    std::cout << "  GET /api/health     - Health check" << std::endl;
    
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    api_server.stop();
    service.stop();
    
    return 0;
}
