#include <gtest/gtest.h>
#include "process_collector.hpp"

using namespace serverwatch;

TEST(ProcessCollectorTest, ReturnsValidMetrics) {
    ProcessCollector collector;
    ProcessMetrics metrics = collector.collect(5);
    
    EXPECT_FALSE(metrics.top_processes.empty());
    EXPECT_LE(metrics.top_processes.size(), 5);
}

TEST(ProcessCollectorTest, ProcessesHaveValidData) {
    ProcessCollector collector;
    ProcessMetrics metrics = collector.collect(10);
    
    for (const auto& process : metrics.top_processes) {
        EXPECT_GT(process.pid, 0);
        EXPECT_FALSE(process.name.empty());
        EXPECT_GE(process.cpu_percent, 0.0);
        EXPECT_LE(process.cpu_percent, 100.0 * 16);
        EXPECT_GE(process.memory_bytes, 0);
    }
}

TEST(ProcessCollectorTest, ProcessesSortedByCpu) {
    ProcessCollector collector;
    ProcessMetrics metrics = collector.collect(10);
    
    if (metrics.top_processes.size() > 1) {
        for (size_t i = 0; i < metrics.top_processes.size() - 1; ++i) {
            EXPECT_GE(metrics.top_processes[i].cpu_percent, 
                     metrics.top_processes[i + 1].cpu_percent);
        }
    }
}

TEST(ProcessCollectorTest, RespectsTopNParameter) {
    ProcessCollector collector;
    
    ProcessMetrics metrics3 = collector.collect(3);
    ProcessMetrics metrics10 = collector.collect(10);
    
    EXPECT_LE(metrics3.top_processes.size(), 3);
    EXPECT_LE(metrics10.top_processes.size(), 10);
}

TEST(ProcessCollectorTest, ConsistentPidFormat) {
    ProcessCollector collector;
    ProcessMetrics metrics = collector.collect(5);
    
    for (const auto& process : metrics.top_processes) {
        EXPECT_LT(process.pid, 100000);
    }
}
