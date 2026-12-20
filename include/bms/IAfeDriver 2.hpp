/**
 * @file    IAfeDriver.hpp
 * @brief   Hardware-independent interface of a cell-monitoring analog front end (AFE).
 */
#ifndef BMS_IAFE_DRIVER_HPP
#define BMS_IAFE_DRIVER_HPP

#include "bms/Types.hpp"

namespace bms {

/**
 * @brief Interface implemented by every AFE driver (ADBMS6832, simulators, mocks).
 *
 * The rest of the CDD only depends on this interface, never on a concrete chip.
 */
class IAfeDriver {
  public:
    IAfeDriver() = default;
    IAfeDriver(const IAfeDriver&) = delete;
    IAfeDriver& operator=(const IAfeDriver&) = delete;
    IAfeDriver(IAfeDriver&&) = delete;
    IAfeDriver& operator=(IAfeDriver&&) = delete;
    virtual ~IAfeDriver() = default;

    /**
     * @brief  Wakes the chain, writes the configuration and starts continuous measurement.
     * @return AfeStatus::Ok on success.
     */
    virtual AfeStatus init() = 0;

    /**
     * @brief  Reads the latest cell voltages of all devices.
     * @param  out Receives the voltages. Only valid when AfeStatus::Ok is returned.
     * @return AfeStatus::Ok, or the first error detected.
     */
    virtual AfeStatus readCellVoltages(PackVoltages& out) = 0;
};

}  // namespace bms

#endif  // BMS_IAFE_DRIVER_HPP
