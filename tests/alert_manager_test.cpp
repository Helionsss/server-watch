#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "alert_manager.hpp"

using namespace serverwatch;

class AlertManagerTest : public ::testing::Test {
protected:
    AlertManager manager;
    std::vector<Alert> captured_alerts;
    
    void SetUp() override {
        captured_alerts.clear();
        manager.set_callback([this](const Alert& alert) {
            captured_alerts.push_back(alert);
        });
    }
};

TEST_F(AlertManagerTest, CpuAverageThresholdTriggersAlert) {
    ThresholdConfig config;
    config.cpu_average_percent = 80.0;
    manager.set_thresholds(config);
    
    manager.check_cpu_average(85.0);
    
    ASSERT_EQ(captured_alerts.size(), 1);
    EXPECT_EQ(captured_alerts[0].metric_type, MetricType::CPU_AVERAGE);
    EXPECT_EQ(captured_alerts[0].value, 85.0);
    EXPECT_EQ(captured_alerts[0].threshold, 80.0);
}

TEST_F(AlertManagerTest, CpuAverageBelowThresholdNoAlert) {
    ThresholdConfig config;
    config.cpu_average_percent = 80.0;
    manager.set_thresholds(config);
    
    manager.check_cpu_average(75.0);
    
    EXPECT_EQ(captured_alerts.size(), 0);
}

TEST_F(AlertManagerTest, RamPercentThresholdTriggersAlert) {
    ThresholdConfig config;
    config.ram_percent = 90.0;
    manager.set_thresholds(config);
    
    manager.check_ram_percent(95.0);
    
    ASSERT_EQ(captured_alerts.size(), 1);
    EXPECT_EQ(captured_alerts[0].metric_type, MetricType::RAM_PERCENT);
    EXPECT_EQ(captured_alerts[0].value, 95.0);
}

TEST_F(AlertManagerTest, DiskPercentThresholdTriggersAlert) {
    ThresholdConfig config;
    config.disk_percent = 85.0;
    manager.set_thresholds(config);
    
    manager.check_disk_percent(90.0);
    
    ASSERT_EQ(captured_alerts.size(), 1);
    EXPECT_EQ(captured_alerts[0].metric_type, MetricType::DISK_PERCENT);
}

TEST_F(AlertManagerTest, MultipleThresholdsWork) {
    ThresholdConfig config;
    config.cpu_average_percent = 80.0;
    config.ram_percent = 90.0;
    manager.set_thresholds(config);
    
    manager.check_cpu_average(85.0);
    manager.check_ram_percent(95.0);
    
    EXPECT_EQ(captured_alerts.size(), 2);
}

TEST_F(AlertManagerTest, NoThresholdSetNoAlert) {
    ThresholdConfig config;
    manager.set_thresholds(config);
    
    manager.check_cpu_average(100.0);
    manager.check_ram_percent(100.0);
    manager.check_disk_percent(100.0);
    
    EXPECT_EQ(captured_alerts.size(), 0);
}

TEST_F(AlertManagerTest, CpuCoreThresholdTriggersAlert) {
    ThresholdConfig config;
    config.cpu_core_percent = 90.0;
    manager.set_thresholds(config);
    
    manager.check_cpu_core(0, 95.0);
    
    ASSERT_EQ(captured_alerts.size(), 1);
    EXPECT_EQ(captured_alerts[0].metric_type, MetricType::CPU_CORE);
    EXPECT_EQ(captured_alerts[0].value, 95.0);
}

TEST_F(AlertManagerTest, RamMbThresholdTriggersAlert) {
    ThresholdConfig config;
    config.ram_mb = 8000;
    manager.set_thresholds(config);
    
    manager.check_ram_mb(9000);
    
    ASSERT_EQ(captured_alerts.size(), 1);
    EXPECT_EQ(captured_alerts[0].metric_type, MetricType::RAM_MB);
}

TEST_F(AlertManagerTest, DiskGbThresholdTriggersAlert) {
    ThresholdConfig config;
    config.disk_gb = 100;
    manager.set_thresholds(config);
    
    manager.check_disk_gb(150);
    
    ASSERT_EQ(captured_alerts.size(), 1);
    EXPECT_EQ(captured_alerts[0].metric_type, MetricType::DISK_GB);
}
