#include <gtest/gtest.h>
#include <thread>
#include <chrono>
#include "metrics_service.hpp"

using namespace serverwatch;

class MetricsServiceTest : public ::testing::Test {
protected:
    MetricsService service;
};

TEST_F(MetricsServiceTest, StartsAndStops) {
    EXPECT_FALSE(service.is_running());
    
    service.start(std::chrono::seconds(1));
    EXPECT_TRUE(service.is_running());
    
    service.stop();
    EXPECT_FALSE(service.is_running());
}

TEST_F(MetricsServiceTest, CollectsMetrics) {
    service.start(std::chrono::seconds(1));
    
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    
    AllMetrics metrics = service.get_latest_metrics();
    
    EXPECT_FALSE(metrics.cpu.core_usage.empty());
    EXPECT_GT(metrics.ram.total_mb, 0);
    EXPECT_GT(metrics.disk.total_gb, 0);
    EXPECT_GT(metrics.uptime.uptime_seconds, 0);
    
    service.stop();
}

TEST_F(MetricsServiceTest, MetricsUpdateOverTime) {
    service.start(std::chrono::seconds(1));
    
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    AllMetrics metrics1 = service.get_latest_metrics();
    
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    AllMetrics metrics2 = service.get_latest_metrics();
    
    EXPECT_NE(metrics1.timestamp, metrics2.timestamp);
    
    service.stop();
}

TEST_F(MetricsServiceTest, AlertsWork) {
    std::atomic<int> alert_count{0};
    
    service.set_alert_callback([&alert_count](const Alert&) {
        alert_count++;
    });
    
    ThresholdConfig config;
    config.cpu_average_percent = 0.0;
    config.ram_percent = 0.0;
    config.disk_percent = 0.0;
    service.set_alert_thresholds(config);
    
    service.start(std::chrono::seconds(1));
    
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    
    service.stop();
    
    EXPECT_GT(alert_count.load(), 0);
}

TEST_F(MetricsServiceTest, ThreadSafeAccess) {
    service.start(std::chrono::seconds(1));
    
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    
    std::atomic<bool> stop{false};
    std::vector<std::thread> readers;
    
    for (int i = 0; i < 5; ++i) {
        readers.emplace_back([this, &stop]() {
            while (!stop.load()) {
                auto metrics = this->service.get_latest_metrics();
                EXPECT_GT(metrics.ram.total_mb, 0);
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        });
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    stop.store(true);
    
    for (auto& thread : readers) {
        thread.join();
    }
    
    service.stop();
}

TEST_F(MetricsServiceTest, ProcessMetricsCollected) {
    service.start(std::chrono::seconds(1));
    
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    
    AllMetrics metrics = service.get_latest_metrics();
    
    EXPECT_FALSE(metrics.processes.top_processes.empty());
    
    service.stop();
}
