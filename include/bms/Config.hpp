/**
 * @file    Config.hpp
 * @brief   Compile-time configuration of the BMS Complex Device Driver (CDD).
 *
 * All tunable numbers live here so that they are easy to review and change.
 * In a real AUTOSAR project these values would come from the ECU configuration
 * (ARXML) and be generated into a *_Cfg.h file.
 */
#ifndef BMS_CONFIG_HPP
#define BMS_CONFIG_HPP

#include <cstdint>

namespace bms::config {

/// Number of series cells measured by one ADBMS6832 device.
inline constexpr std::uint8_t kCellsPerDevice = 18U;

/// Number of ADBMS6832 devices in the isoSPI daisy chain.
inline constexpr std::uint8_t kNumDevices = 2U;

/// Cell over-voltage threshold in millivolts (typical NMC Li-ion limit).
inline constexpr std::int32_t kOverVoltageMv = 4200;

/// Cell under-voltage threshold in millivolts.
inline constexpr std::int32_t kUnderVoltageMv = 2800;

/// Number of consecutive MainFunction cycles a fault must be present before it is set
/// (and absent before it is cleared).
inline constexpr std::uint8_t kFaultDebounceCycles = 3U;

static_assert(kCellsPerDevice <= 18U, "ADBMS6832 measures at most 18 cells");
static_assert(kNumDevices >= 1U, "At least one AFE device is required");
static_assert(kUnderVoltageMv < kOverVoltageMv, "UV threshold must be below OV threshold");

}  // namespace bms::config

#endif  // BMS_CONFIG_HPP
