#include <gtest/gtest.h>
#include "disk_collector.hpp"

using namespace serverwatch;

TEST(DiskCollectorTest, ReturnsValidMetrics) {
    DiskCollector collector;
    DiskMetrics metrics = collector.collect();
    
    EXPECT_GT(metrics.total_gb, 0);
    EXPECT_GE(metrics.used_gb, 0);
    EXPECT_LE(metrics.used_gb, metrics.total_gb);
}

TEST(DiskCollectorTest, PercentageMatchesUsage) {
    DiskCollector collector;
    DiskMetrics metrics = collector.collect();
    
    double expected_percent = (static_cast<double>(metrics.used_gb) / 
                               static_cast<double>(metrics.total_gb)) * 100.0;
    
    EXPECT_NEAR(metrics.used_percent, expected_percent, 0.01);
}

TEST(DiskCollectorTest, PercentageInValidRange) {
    DiskCollector collector;
    DiskMetrics metrics = collector.collect();
    
    EXPECT_GE(metrics.used_percent, 0.0);
    EXPECT_LE(metrics.used_percent, 100.0);
}

TEST(DiskCollectorTest, ReasonableDiskValues) {
    DiskCollector collector;
    DiskMetrics metrics = collector.collect();
    
    EXPECT_GT(metrics.total_gb, 10);
    EXPECT_LT(metrics.total_gb, 100000);
    EXPECT_GT(metrics.used_gb, 0);
}
