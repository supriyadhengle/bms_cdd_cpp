/**
 * @file    CellMonitor.cpp
 * @brief   Implementation of cell statistics and OV/UV supervision.
 */
#include "bms/CellMonitor.hpp"

#include <limits>

namespace bms {

CellStatistics CellMonitor::computeStatistics(const PackVoltages& voltages) {
    CellStatistics stats{};
    stats.min = CellVoltage{std::numeric_limits<std::int32_t>::max()};
    stats.max = CellVoltage{std::numeric_limits<std::int32_t>::min()};

    std::int64_t sum = 0;
    std::uint16_t index = 0U;
    for (const DeviceVoltages& device : voltages) {
        for (const CellVoltage cell : device) {
            if (cell < stats.min) {
                stats.min = cell;
                stats.minCellIndex = index;
            }
            if (cell > stats.max) {
                stats.max = cell;
                stats.maxCellIndex = index;
            }
            sum += cell.mv();
            ++index;
        }
    }
    stats.average = CellVoltage{static_cast<std::int32_t>(sum / static_cast<std::int64_t>(index))};
    return stats;
}

CellStatistics CellMonitor::evaluate(const PackVoltages& voltages) {
    const CellStatistics stats = computeStatistics(voltages);

    const bool ovPresent = stats.max > CellVoltage{config::kOverVoltageMv};
    const bool uvPresent = stats.min < CellVoltage{config::kUnderVoltageMv};

    faults_.set(static_cast<std::size_t>(FaultId::CellOverVoltage), overVoltage_.update(ovPresent));
    faults_.set(static_cast<std::size_t>(FaultId::CellUnderVoltage),
                underVoltage_.update(uvPresent));
    return stats;
}

void CellMonitor::reportCommunication(bool communicationOk) {
    faults_.set(static_cast<std::size_t>(FaultId::AfeCommunication),
                communication_.update(!communicationOk));
}

}  // namespace bms
