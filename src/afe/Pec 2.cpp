/**
 * @file    Pec.cpp
 * @brief   PEC15 / PEC10 calculation for the ADBMS683x family.
 */
#include "bms/Pec.hpp"

namespace bms::pec {

std::uint16_t pec15(const std::uint8_t* data, std::size_t length) {
    // Work in 32-bit unsigned to avoid surprises from integer promotion of uint16_t.
    std::uint32_t remainder = kPecSeed;
    for (std::size_t i = 0U; i < length; ++i) {
        const std::uint32_t index = ((remainder >> 7U) ^ data[i]) & 0xFFU;
        remainder = ((remainder << 8U) ^ kPec15Table[index]) & 0x7FFFU;
    }
    // The device stores the 15-bit PEC in a 16-bit field with a trailing 0 bit.
    return static_cast<std::uint16_t>(remainder << 1U);
}

std::uint16_t pec10(const std::uint8_t* data, std::size_t length, std::uint8_t commandCounter) {
    std::uint32_t remainder = kPecSeed;
    for (std::size_t i = 0U; i < length; ++i) {
        const std::uint32_t index = ((remainder >> 2U) ^ data[i]) & 0xFFU;
        remainder = ((remainder << 8U) ^ kPec10Table[index]) & 0x03FFU;
    }
    // The 6 command-counter bits are part of the protected data.
    remainder ^= (static_cast<std::uint32_t>(commandCounter) & 0x3FU) << 4U;
    for (int bit = 0; bit < 6; ++bit) {
        if ((remainder & 0x0200U) != 0U) {
            remainder = (remainder << 1U) ^ kPec10Polynomial;
        } else {
            remainder <<= 1U;
        }
    }
    return static_cast<std::uint16_t>(remainder & 0x03FFU);
}

}  // namespace bms::pec
