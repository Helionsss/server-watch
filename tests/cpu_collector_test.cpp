#include <gtest/gtest.h>
#include "cpu_collector.hpp"

using namespace serverwatch;

TEST(CpuCollectorTest, ReturnsValidMetrics) {
    CpuCollector collector;
    CpuMetrics metrics = collector.collect();
    
    EXPECT_FALSE(metrics.core_usage.empty());
    EXPECT_GE(metrics.core_usage.size(), 1);
    
    for (const auto& usage : metrics.core_usage) {
        EXPECT_GE(usage, 0.0);
        EXPECT_LE(usage, 100.0);
    }
}

TEST(CpuCollectorTest, AverageUsageMatchesCores) {
    CpuCollector collector;
    CpuMetrics metrics = collector.collect();
    
    double sum = 0.0;
    for (const auto& usage : metrics.core_usage) {
        sum += usage;
    }
    double expected_average = sum / metrics.core_usage.size();
    
    EXPECT_NEAR(metrics.average_usage, expected_average, 0.01);
}

TEST(CpuCollectorTest, AverageUsageInValidRange) {
    CpuCollector collector;
    CpuMetrics metrics = collector.collect();
    
    EXPECT_GE(metrics.average_usage, 0.0);
    EXPECT_LE(metrics.average_usage, 100.0);
}

TEST(CpuCollectorTest, MultipleCollectionsProduceData) {
    CpuCollector collector;
    
    CpuMetrics metrics1 = collector.collect();
    CpuMetrics metrics2 = collector.collect();
    
    EXPECT_EQ(metrics1.core_usage.size(), metrics2.core_usage.size());
    EXPECT_FALSE(metrics1.core_usage.empty());
    EXPECT_FALSE(metrics2.core_usage.empty());
}
