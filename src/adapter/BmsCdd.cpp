/**
 * @file    BmsCdd.cpp
 * @brief   C (AUTOSAR) interface of the CDD, implemented on top of the C++ core.
 *
 * This file is the boundary between the C world (RTE, BSW scheduler, DEM)
 * and the C++ world (driver, monitor). Nothing in the C++ core includes an
 * AUTOSAR header; only this adapter does.
 */
#include "bms/BmsCdd.h"

#include <algorithm>
#include <optional>

#include "Dem.h"
#include "Rte_BmsCdd.h"
#include "bms/Adbms6832Driver.hpp"
#include "bms/CellMonitor.hpp"
#include "bms/Platform.hpp"

namespace {

/// Everything the CDD needs at run time. Lives in static memory, never on the heap.
struct CddContext {
    /// @param spi SPI port of the AFE chain.
    explicit CddContext(bms::ISpi& spi) : driver{spi} {}

    bms::Adbms6832Driver driver;   ///< AFE driver.
    bms::CellMonitor monitor;      ///< Fault supervision.
    bms::PackVoltages voltages{};  ///< Last valid voltages.
    bool voltagesValid{false};     ///< True once one read succeeded.
};

/// Empty until BmsCdd_Init() is called. std::optional gives static storage without heap.
std::optional<CddContext> g_context;

/**
 * @brief  Converts a fault bitset to the BMSCDD_FAULT_* mask of the C API.
 * @param  faults Debounced faults.
 * @return Bit mask.
 */
uint32 toFaultMask(const bms::FaultFlags& faults) {
    return static_cast<uint32>(faults.to_ulong());
}

/**
 * @brief  Saturates a millivolt value to the uint16 range used on the RTE.
 * @param  voltage Cell voltage.
 * @return Voltage in mV, limited to 0..65535.
 */
uint16 toRteMillivolt(bms::CellVoltage voltage) {
    return static_cast<uint16>(std::clamp<std::int32_t>(voltage.mv(), 0, 0xFFFF));
}

/**
 * @brief Reports one monitor result to the DEM.
 * @param eventId DEM event.
 * @param failed  True if the fault is active.
 */
void reportToDem(Dem_EventIdType eventId, bool failed) {
    (void)Dem_SetEventStatus(eventId, failed ? DEM_EVENT_STATUS_FAILED : DEM_EVENT_STATUS_PASSED);
}

}  // namespace

extern "C" {

void BmsCdd_Init(void) {
    g_context.emplace(bms::platform::afeSpi());
    const bool ok = (g_context->driver.init() == bms::AfeStatus::Ok);
    g_context->monitor.reportCommunication(ok);
}

void BmsCdd_MainFunction(void) {
    if (!g_context.has_value()) {
        return;  // Not initialised: a real CDD would report to DET here.
    }
    CddContext& ctx = *g_context;

    bms::PackVoltages measured{};
    const bool ok = (ctx.driver.readCellVoltages(measured) == bms::AfeStatus::Ok);
    ctx.monitor.reportCommunication(ok);

    if (ok) {
        ctx.voltages = measured;
        ctx.voltagesValid = true;
        const bms::CellStatistics stats = ctx.monitor.evaluate(ctx.voltages);
        (void)Rte_Write_PpCellStats_MinCellVoltage(toRteMillivolt(stats.min));
        (void)Rte_Write_PpCellStats_MaxCellVoltage(toRteMillivolt(stats.max));
    }

    const bms::FaultFlags& faults = ctx.monitor.faults();
    (void)Rte_Write_PpBmsFaults_FaultBits(toFaultMask(faults));
    reportToDem(DemConf_DemEventParameter_BMS_CELL_OV,
                faults.test(static_cast<std::size_t>(bms::FaultId::CellOverVoltage)));
    reportToDem(DemConf_DemEventParameter_BMS_CELL_UV,
                faults.test(static_cast<std::size_t>(bms::FaultId::CellUnderVoltage)));
    reportToDem(DemConf_DemEventParameter_BMS_AFE_COMM,
                faults.test(static_cast<std::size_t>(bms::FaultId::AfeCommunication)));
}

Std_ReturnType BmsCdd_GetCellVoltage(uint8 device, uint8 cell, uint16* voltageMv) {
    if (!g_context.has_value() || !g_context->voltagesValid || voltageMv == nullptr ||
        device >= bms::config::kNumDevices || cell >= bms::config::kCellsPerDevice) {
        return E_NOT_OK;
    }
    *voltageMv = toRteMillivolt(g_context->voltages[device][cell]);
    return E_OK;
}

uint32 BmsCdd_GetFaults(void) {
    return g_context.has_value() ? toFaultMask(g_context->monitor.faults()) : 0U;
}

}  // extern "C"
