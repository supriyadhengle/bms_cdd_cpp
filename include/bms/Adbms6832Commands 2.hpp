/**
 * @file    Adbms6832Commands.hpp
 * @brief   ADBMS6832 command codes and register layout.
 *
 * @warning The opcodes are taken from the public foxBMS 2 driver for the
 *          ADES1830, which shares the ADBMS683x command set. Verify every value
 *          against the official ADBMS6832 data sheet (available from Analog
 *          Devices on request) before using this code with real hardware.
 */
#ifndef BMS_ADBMS6832_COMMANDS_HPP
#define BMS_ADBMS6832_COMMANDS_HPP

#include <array>
#include <cstdint>

namespace bms::adbms {

/**
 * @brief Description of one ADBMS6832 command.
 */
struct Command {
    std::uint8_t byte0;       ///< First command byte (sent first).
    std::uint8_t byte1;       ///< Second command byte.
    bool incrementsCounter;   ///< True if the device increments its command counter.
    std::uint8_t dataLength;  ///< Data bytes per device (0 or 6).
};

/// Bytes in one register group.
inline constexpr std::uint8_t kRegisterSize = 6U;
/// Command (2 bytes) + PEC15 (2 bytes).
inline constexpr std::uint8_t kCommandFrameSize = 4U;
/// Register data (6 bytes) + PEC10 with command counter (2 bytes).
inline constexpr std::uint8_t kDataFrameSize = 8U;
/// Cell results per voltage register group.
inline constexpr std::uint8_t kCellsPerRegister = 3U;
/// Highest command counter value; after it the counter restarts at 1.
inline constexpr std::uint8_t kCommandCounterMax = 63U;

/// @name Configuration
/// @{
inline constexpr Command WRCFGA{0x00U, 0x01U, true, 6U};   ///< Write configuration group A.
inline constexpr Command WRCFGB{0x00U, 0x24U, true, 6U};   ///< Write configuration group B.
inline constexpr Command RDCFGA{0x00U, 0x02U, false, 6U};  ///< Read configuration group A.
inline constexpr Command RDCFGB{0x00U, 0x26U, false, 6U};  ///< Read configuration group B.
/// @}

/// @name Conversions
/// @{
inline constexpr Command ADCV{0x02U, 0x60U, true,
                              0U};  ///< Start C-ADC cell conversion. Option
                                    ///< bits: RD = byte0 bit0, CONT = byte1
                                    ///< bit7, DCP = bit4, RSTF = bit2, OW = bits1..0.
/// ADCV with CONT (continuous) and RD (redundant S-ADC) set.
inline constexpr Command ADCV_CONT_RD{0x03U, 0xE0U, true, 0U};
inline constexpr Command ADSV{0x01U, 0x68U, true, 0U};  ///< Start S-ADC conversion.
inline constexpr Command ADAX{0x04U, 0x10U, true, 0U};  ///< Start GPIO / aux conversion.
/// @}

/// @name Result registers
/// @{
inline constexpr Command RDCVA{0x00U, 0x04U, false, 6U};    ///< Cells 1-3 (C-ADC).
inline constexpr Command RDCVB{0x00U, 0x06U, false, 6U};    ///< Cells 4-6.
inline constexpr Command RDCVC{0x00U, 0x08U, false, 6U};    ///< Cells 7-9.
inline constexpr Command RDCVD{0x00U, 0x0AU, false, 6U};    ///< Cells 10-12.
inline constexpr Command RDCVE{0x00U, 0x09U, false, 6U};    ///< Cells 13-15.
inline constexpr Command RDCVF{0x00U, 0x0BU, false, 6U};    ///< Cells 16-18.
inline constexpr Command RDSVA{0x00U, 0x03U, false, 6U};    ///< Cells 1-3 (S-ADC, redundant).
inline constexpr Command RDAUXA{0x00U, 0x19U, false, 6U};   ///< GPIO / aux group A.
inline constexpr Command RDSTATC{0x00U, 0x32U, false, 6U};  ///< Status C (fault flags).
/// @}

/// @name Control
/// @{
inline constexpr Command WRPWMA{0x00U, 0x20U, true, 6U};   ///< Write balancing PWM A.
inline constexpr Command WRPWMB{0x00U, 0x21U, true, 6U};   ///< Write balancing PWM B.
inline constexpr Command SNAP{0x00U, 0x2DU, true, 0U};     ///< Freeze result registers.
inline constexpr Command UNSNAP{0x00U, 0x2FU, true, 0U};   ///< Release result registers.
inline constexpr Command MUTE{0x00U, 0x28U, true, 0U};     ///< Pause balancing.
inline constexpr Command UNMUTE{0x00U, 0x29U, true, 0U};   ///< Resume balancing.
inline constexpr Command CLRCELL{0x07U, 0x11U, true, 0U};  ///< Clear cell registers.
inline constexpr Command RSTCC{0x00U, 0x2EU, false, 0U};   ///< Reset command counter to 0.
inline constexpr Command SRST{0x00U, 0x27U, false, 0U};    ///< Soft reset.
/// @}

/// Cell voltage read commands, in register order A..F.
inline constexpr std::array<Command, 6> kCellVoltageGroups{RDCVA, RDCVB, RDCVC,
                                                           RDCVD, RDCVE, RDCVF};

/// @name Raw code to voltage: V = code x 150 uV + 1.5 V
/// @{
inline constexpr std::int32_t kCodeLsbMicroVolt = 150;      ///< Weight of one code step in uV.
inline constexpr std::int32_t kCodeOffsetMilliVolt = 1500;  ///< Voltage of code 0 in mV.
/// @}

/**
 * @brief  Converts a raw signed 16-bit cell result to millivolts.
 * @param  code Raw register value.
 * @return Voltage in mV, rounded to the nearest millivolt.
 */
constexpr std::int32_t codeToMilliVolt(std::int16_t code) {
    const std::int32_t microVolt = static_cast<std::int32_t>(code) * kCodeLsbMicroVolt;
    const std::int32_t rounded =
        (microVolt >= 0) ? (microVolt + 500) / 1000 : (microVolt - 500) / 1000;
    return rounded + kCodeOffsetMilliVolt;
}

/**
 * @brief  Converts millivolts to the nearest raw cell result (used by the simulator).
 * @param  millivolts Voltage in mV.
 * @return Raw register value.
 */
constexpr std::int16_t milliVoltToCode(std::int32_t millivolts) {
    const std::int32_t microVolt = (millivolts - kCodeOffsetMilliVolt) * 1000;
    const std::int32_t half = kCodeLsbMicroVolt / 2;
    const std::int32_t code = (microVolt >= 0) ? (microVolt + half) / kCodeLsbMicroVolt
                                               : (microVolt - half) / kCodeLsbMicroVolt;
    return static_cast<std::int16_t>(code);
}

static_assert(codeToMilliVolt(0) == 1500, "Zero code must be 1.5 V");
static_assert(codeToMilliVolt(milliVoltToCode(3300)) == 3300, "Round trip failed");

}  // namespace bms::adbms

#endif  // BMS_ADBMS6832_COMMANDS_HPP
