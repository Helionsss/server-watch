#include <gtest/gtest.h>
#include "ram_collector.hpp"

using namespace serverwatch;

TEST(RamCollectorTest, ReturnsValidMetrics) {
    RamCollector collector;
    RamMetrics metrics = collector.collect();
    
    EXPECT_GT(metrics.total_mb, 0);
    EXPECT_GE(metrics.used_mb, 0);
    EXPECT_LE(metrics.used_mb, metrics.total_mb);
}

TEST(RamCollectorTest, PercentageMatchesUsage) {
    RamCollector collector;
    RamMetrics metrics = collector.collect();
    
    double expected_percent = (static_cast<double>(metrics.used_mb) / 
                               static_cast<double>(metrics.total_mb)) * 100.0;
    
    EXPECT_NEAR(metrics.used_percent, expected_percent, 0.01);
}

TEST(RamCollectorTest, PercentageInValidRange) {
    RamCollector collector;
    RamMetrics metrics = collector.collect();
    
    EXPECT_GE(metrics.used_percent, 0.0);
    EXPECT_LE(metrics.used_percent, 100.0);
}

TEST(RamCollectorTest, ConsistentTotalMemory) {
    RamCollector collector;
    
    RamMetrics metrics1 = collector.collect();
    RamMetrics metrics2 = collector.collect();
    
    EXPECT_EQ(metrics1.total_mb, metrics2.total_mb);
}

TEST(RamCollectorTest, ReasonableMemoryValues) {
    RamCollector collector;
    RamMetrics metrics = collector.collect();
    
    EXPECT_GT(metrics.total_mb, 1024);
    EXPECT_LT(metrics.total_mb, 1024 * 1024);
}
