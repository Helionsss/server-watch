#include <gtest/gtest.h>
#include <thread>
#include "uptime_collector.hpp"

using namespace serverwatch;

TEST(UptimeCollectorTest, ReturnsValidMetrics) {
    UptimeCollector collector;
    UptimeMetrics metrics = collector.collect();
    
    EXPECT_GT(metrics.uptime_seconds, 0);
}

TEST(UptimeCollectorTest, PercentageInValidRange) {
    UptimeCollector collector;
    UptimeMetrics metrics = collector.collect();
    
    EXPECT_GE(metrics.uptime_percent, 0.0);
    EXPECT_LE(metrics.uptime_percent, 100.0);
}

TEST(UptimeCollectorTest, UptimeDoesNotDecrease) {
    UptimeCollector collector;
    
    UptimeMetrics metrics1 = collector.collect();
    
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    UptimeMetrics metrics2 = collector.collect();
    
    EXPECT_GE(metrics2.uptime_seconds, metrics1.uptime_seconds);
}

TEST(UptimeCollectorTest, SystemUptimeIsReasonable) {
    UptimeCollector collector;
    UptimeMetrics metrics = collector.collect();
    
    EXPECT_GT(metrics.uptime_seconds, 10);
    EXPECT_LT(metrics.uptime_seconds, 365 * 24 * 3600);
}
