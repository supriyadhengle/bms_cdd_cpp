/**
 * @file    test_CellMonitor.cpp
 * @brief   Unit tests for cell statistics and OV/UV supervision.
 */
#include <gtest/gtest.h>

#include "bms/CellMonitor.hpp"

namespace {

using bms::CellVoltage;
using bms::FaultId;

bms::PackVoltages packAt(int mv) {
    bms::PackVoltages pack{};
    for (auto& device : pack) {
        device.fill(CellVoltage{mv});
    }
    return pack;
}

bool hasFault(const bms::CellMonitor& monitor, FaultId id) {
    return monitor.faults().test(static_cast<std::size_t>(id));
}

}  // namespace

TEST(CellMonitor, StatisticsOfUniformPack) {
    const auto stats = bms::CellMonitor::computeStatistics(packAt(3300));
    EXPECT_EQ(stats.min.mv(), 3300);
    EXPECT_EQ(stats.max.mv(), 3300);
    EXPECT_EQ(stats.average.mv(), 3300);
}

TEST(CellMonitor, FindsMinAndMaxCell) {
    auto pack = packAt(3300);
    pack[0][4] = CellVoltage{3100};
    pack[1][2] = CellVoltage{3500};
    const auto stats = bms::CellMonitor::computeStatistics(pack);
    EXPECT_EQ(stats.min.mv(), 3100);
    EXPECT_EQ(stats.minCellIndex, 4U);
    EXPECT_EQ(stats.max.mv(), 3500);
    EXPECT_EQ(stats.maxCellIndex, bms::config::kCellsPerDevice + 2U);
}

TEST(CellMonitor, NoFaultsInNormalRange) {
    bms::CellMonitor monitor;
    for (int i = 0; i < 5; ++i) {
        monitor.evaluate(packAt(3700));
    }
    EXPECT_TRUE(monitor.faults().none());
}

TEST(CellMonitor, DetectsOverVoltageAfterDebounce) {
    bms::CellMonitor monitor;
    auto pack = packAt(3700);
    pack[1][10] = CellVoltage{4250};
    for (int i = 1; i < bms::config::kFaultDebounceCycles; ++i) {
        monitor.evaluate(pack);
        EXPECT_FALSE(hasFault(monitor, FaultId::CellOverVoltage)) << "cycle " << i;
    }
    monitor.evaluate(pack);
    EXPECT_TRUE(hasFault(monitor, FaultId::CellOverVoltage));
}

TEST(CellMonitor, DetectsUnderVoltageAfterDebounce) {
    bms::CellMonitor monitor;
    auto pack = packAt(3700);
    pack[0][0] = CellVoltage{2500};
    for (int i = 0; i < bms::config::kFaultDebounceCycles; ++i) {
        monitor.evaluate(pack);
    }
    EXPECT_TRUE(hasFault(monitor, FaultId::CellUnderVoltage));
    EXPECT_FALSE(hasFault(monitor, FaultId::CellOverVoltage));
}

TEST(CellMonitor, ThresholdItselfIsNotAFault) {
    bms::CellMonitor monitor;
    auto pack = packAt(3700);
    pack[0][0] = CellVoltage{bms::config::kOverVoltageMv};
    for (int i = 0; i < 5; ++i) {
        monitor.evaluate(pack);
    }
    EXPECT_FALSE(hasFault(monitor, FaultId::CellOverVoltage));
}

TEST(CellMonitor, CommunicationFaultIsDebounced) {
    bms::CellMonitor monitor;
    for (int i = 0; i < bms::config::kFaultDebounceCycles; ++i) {
        monitor.reportCommunication(false);
    }
    EXPECT_TRUE(hasFault(monitor, FaultId::AfeCommunication));
}
