/**
 * @file    CellMonitor.hpp
 * @brief   Cell voltage statistics and over/under-voltage supervision.
 */
#ifndef BMS_CELL_MONITOR_HPP
#define BMS_CELL_MONITOR_HPP

#include <bitset>
#include <cstddef>
#include <cstdint>

#include "bms/Config.hpp"
#include "bms/Debouncer.hpp"
#include "bms/Types.hpp"

namespace bms {

/**
 * @brief Faults detected by the CDD. The value is the bit position in bms::FaultFlags.
 */
enum class FaultId : std::uint8_t {
    CellOverVoltage = 0U,   ///< At least one cell above config::kOverVoltageMv.
    CellUnderVoltage = 1U,  ///< At least one cell below config::kUnderVoltageMv.
    AfeCommunication = 2U,  ///< PEC or command-counter error talking to the AFE.
    Count                   ///< Number of faults (keep last).
};

/// One bit per bms::FaultId.
using FaultFlags = std::bitset<static_cast<std::size_t>(FaultId::Count)>;

/**
 * @brief Summary values of one measurement cycle.
 */
struct CellStatistics {
    CellVoltage min;                ///< Lowest cell voltage.
    CellVoltage max;                ///< Highest cell voltage.
    CellVoltage average;            ///< Average cell voltage.
    std::uint16_t minCellIndex{0};  ///< Index of the lowest cell (device * cellsPerDevice + cell).
    std::uint16_t maxCellIndex{0};  ///< Index of the highest cell.
};

/**
 * @brief Evaluates cell voltages every MainFunction cycle.
 */
class CellMonitor {
  public:
    /**
     * @brief  Computes statistics and updates the debounced OV/UV faults.
     * @param  voltages Latest pack voltages.
     * @return Statistics of this cycle.
     */
    CellStatistics evaluate(const PackVoltages& voltages);

    /**
     * @brief  Updates the debounced AFE communication fault.
     * @param  communicationOk True if the last AFE access succeeded.
     */
    void reportCommunication(bool communicationOk);

    /// @return Current debounced faults.
    [[nodiscard]] const FaultFlags& faults() const { return faults_; }

    /**
     * @brief  Calculates statistics without changing any fault state.
     * @param  voltages Pack voltages.
     * @return Statistics.
     */
    static CellStatistics computeStatistics(const PackVoltages& voltages);

  private:
    Debouncer<config::kFaultDebounceCycles> overVoltage_;    ///< Debounces the OV condition.
    Debouncer<config::kFaultDebounceCycles> underVoltage_;   ///< Debounces the UV condition.
    Debouncer<config::kFaultDebounceCycles> communication_;  ///< Debounces AFE errors.
    FaultFlags faults_;                                      ///< Current debounced faults.
};

}  // namespace bms

#endif  // BMS_CELL_MONITOR_HPP
