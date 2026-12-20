/**
 * @file    test_BmsCddAdapter.cpp
 * @brief   Tests of the C (AUTOSAR) interface: BmsCdd_Init / MainFunction / getters.
 *
 * These are small integration tests: they run the real adapter, driver and
 * monitor against the simulator, and check what reached the RTE and DEM stubs.
 */
#include <gtest/gtest.h>

#include "Dem.h"
#include "Rte_BmsCdd.h"
#include "SimulatedAdbms6832.hpp"
#include "bms/BmsCdd.h"

namespace {

class BmsCddAdapter : public ::testing::Test {
  protected:
    void SetUp() override {
        bms::sim::hostSimulator().reset();
        Rte_Stub_Reset();
        Dem_Stub_Reset();
        BmsCdd_Init();
    }

    static void runCycles(int n) {
        for (int i = 0; i < n; ++i) {
            BmsCdd_MainFunction();
        }
    }
};

}  // namespace

TEST_F(BmsCddAdapter, WritesMinMaxToRte) {
    bms::sim::hostSimulator().setCellVoltage(0U, 3U, bms::CellVoltage{3000});
    bms::sim::hostSimulator().setCellVoltage(1U, 7U, bms::CellVoltage{3900});
    runCycles(1);
    EXPECT_EQ(Rte_Stub_Get()->minCellVoltage, 3000U);
    EXPECT_EQ(Rte_Stub_Get()->maxCellVoltage, 3900U);
    EXPECT_EQ(Rte_Stub_Get()->faultBits, 0U);
}

TEST_F(BmsCddAdapter, GetCellVoltageReturnsMeasuredValue) {
    bms::sim::hostSimulator().setCellVoltage(1U, 17U, bms::CellVoltage{3450});
    runCycles(1);
    uint16 mv = 0U;
    ASSERT_EQ(BmsCdd_GetCellVoltage(1U, 17U, &mv), E_OK);
    EXPECT_EQ(mv, 3450U);
}

TEST_F(BmsCddAdapter, GetCellVoltageRejectsBadArguments) {
    runCycles(1);
    uint16 mv = 0U;
    EXPECT_EQ(BmsCdd_GetCellVoltage(bms::config::kNumDevices, 0U, &mv), E_NOT_OK);
    EXPECT_EQ(BmsCdd_GetCellVoltage(0U, bms::config::kCellsPerDevice, &mv), E_NOT_OK);
    EXPECT_EQ(BmsCdd_GetCellVoltage(0U, 0U, nullptr), E_NOT_OK);
}

TEST_F(BmsCddAdapter, OverVoltageReachesRteAndDem) {
    bms::sim::hostSimulator().setCellVoltage(0U, 5U, bms::CellVoltage{4250});
    runCycles(bms::config::kFaultDebounceCycles);
    EXPECT_EQ(BmsCdd_GetFaults() & BMSCDD_FAULT_CELL_OV, BMSCDD_FAULT_CELL_OV);
    EXPECT_EQ(Rte_Stub_Get()->faultBits & BMSCDD_FAULT_CELL_OV, BMSCDD_FAULT_CELL_OV);
    EXPECT_EQ(Dem_Stub_GetLastStatus(DemConf_DemEventParameter_BMS_CELL_OV),
              DEM_EVENT_STATUS_FAILED);
}

TEST_F(BmsCddAdapter, CommunicationLossSetsAfeFault) {
    bms::sim::hostSimulator().setCorruptResponses(true);
    runCycles(bms::config::kFaultDebounceCycles);
    EXPECT_EQ(BmsCdd_GetFaults() & BMSCDD_FAULT_AFE_COMM, BMSCDD_FAULT_AFE_COMM);
    EXPECT_EQ(Dem_Stub_GetLastStatus(DemConf_DemEventParameter_BMS_AFE_COMM),
              DEM_EVENT_STATUS_FAILED);
}
