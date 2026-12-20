/**
 * @file    Types.hpp
 * @brief   Strong types and common data structures used across the BMS CDD.
 *
 * Strong types prevent mixing up units at compile time. For example a
 * @ref bms::CellVoltage cannot be created from a plain integer by accident:
 * @code
 * bms::CellVoltage v = 3300;                 // does NOT compile (explicit constructor)
 * bms::CellVoltage v{3300};                  // OK, intent is visible
 * @endcode
 */
#ifndef BMS_TYPES_HPP
#define BMS_TYPES_HPP

#include <array>
#include <cstdint>

#include "bms/Config.hpp"

namespace bms {

/**
 * @brief Voltage of a single battery cell, stored in millivolts.
 */
class CellVoltage {
  public:
    /// Creates a 0 mV value (needed so that std::array can default-construct elements).
    constexpr CellVoltage() = default;

    /**
     * @brief  Creates a cell voltage.
     * @param  millivolts Voltage in mV.
     */
    explicit constexpr CellVoltage(std::int32_t millivolts) : mv_{millivolts} {}

    /// @return Voltage in millivolts.
    [[nodiscard]] constexpr std::int32_t mv() const { return mv_; }

    /// @name Comparison operators (compare the millivolt values)
    /// @{

    /// Equal.
    friend constexpr bool operator==(CellVoltage lhs, CellVoltage rhs) {
        return lhs.mv_ == rhs.mv_;
    }
    /// Not equal.
    friend constexpr bool operator!=(CellVoltage lhs, CellVoltage rhs) {
        return lhs.mv_ != rhs.mv_;
    }
    /// Less than.
    friend constexpr bool operator<(CellVoltage lhs, CellVoltage rhs) { return lhs.mv_ < rhs.mv_; }
    /// Greater than.
    friend constexpr bool operator>(CellVoltage lhs, CellVoltage rhs) { return lhs.mv_ > rhs.mv_; }
    /// Less or equal.
    friend constexpr bool operator<=(CellVoltage lhs, CellVoltage rhs) {
        return lhs.mv_ <= rhs.mv_;
    }
    /// Greater or equal.
    friend constexpr bool operator>=(CellVoltage lhs, CellVoltage rhs) {
        return lhs.mv_ >= rhs.mv_;
    }
    /// @}

  private:
    std::int32_t mv_{0};  ///< Stored value in millivolts.
};

/// Voltages of all cells of one ADBMS6832 device.
using DeviceVoltages = std::array<CellVoltage, config::kCellsPerDevice>;

/// Voltages of all cells of the whole daisy chain (index 0 = device closest to the MCU).
using PackVoltages = std::array<DeviceVoltages, config::kNumDevices>;

/**
 * @brief Result of an operation on the analog front end (AFE).
 *
 * Used instead of exceptions, which are disabled in embedded builds.
 */
enum class AfeStatus : std::uint8_t {
    Ok,               ///< Operation succeeded.
    PecError,         ///< A received frame failed its PEC (CRC) check.
    CounterMismatch,  ///< The device's command counter does not match the expected value.
    NotInitialized    ///< Driver used before init().
};

}  // namespace bms

#endif  // BMS_TYPES_HPP
